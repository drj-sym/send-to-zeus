// SPDX-License-Identifier: CC0-1.0
#include "transfer.h"

#include <curl/curl.h>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <memory>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace zeus {
namespace {
using std::runtime_error;
using std::string;

// Character sets used to validate numeric labels, suffixes and mount names.
constexpr char decimalDigits[] = "1234567890";
constexpr char hexDigits[] = "ABCDEFabcdef0123456789";
constexpr char mountChars[] = "abcdefABCDEF0123456789-";
constexpr char lowerHex[] = "abcdef0123456789";

string trim(const string& s) {
    auto i = s.find_first_not_of(" \t\r\n");
    return i == string::npos ? "" : s.substr(i, s.find_last_not_of(" \t\r\n") - i + 1);
}

string lower(string s) {
    for (char& c : s) {
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    }
    return s;
}

bool safeChar(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') || c == '-' || c == '_';
}

bool validHost(const string& host) {
    if (host.empty() || host.size() > 253 || host.front() == '.' || host.back() == '.' ||
        host.find("..") != string::npos ||
        !std::all_of(host.begin(), host.end(), [](char c) {
            return (safeChar(c) && c != '_') || c == '.';
        })) return false;
    std::istringstream labels(host);
    string label;
    bool numeric = true, dottedDecimal = true;
    unsigned count = 0;
    while (std::getline(labels, label, '.')) {
        ++count;
        if (label.empty() || label.size() > 63 || label.front() == '-' || label.back() == '-')
            return false;
        if (label.find_first_not_of(decimalDigits) == string::npos) {
            if (label.size() > 3 || (label.size() > 1 && label.front() == '0') ||
                (label.size() == 3 && label > "255")) dottedDecimal = false;
        } else if (lower(label).rfind("0x", 0) == 0 &&
                   label.find_first_not_of(hexDigits, 2) == string::npos) {
            dottedDecimal = false;
        } else numeric = false;
    }
    return !numeric || (count == 4 && dottedDecimal);
}

void validateTarget(const string& host, const string& folder) {
    if (!validHost(host))
        throw runtime_error("Enter only the Zeus host name or IPv4 address, without a port or URL.");
    const string root = folder.rfind("/SD1/",0)==0 || folder.rfind("/SD2/",0)==0
        ? folder.substr(0,5) : "/userdata/";
    if (folder.compare(0, root.size(), root) || folder.size() > 240 || folder.back() == '/')
        throw runtime_error("Choose a dedicated destination folder, such as OpenCPN.");
    static const std::set<string> reserved = {
        "cookies", "gribs", "logs", "manuals", "polars", "transfer", "updaters",
        "updates", "update", "updater", "firmware", "wallpaper", "media", "sd", "sdcard",
        "sd card", "memory card", "settings", "system", "factorydata", "backup", "charts"
    };
    std::istringstream parts(folder.substr(root.size()));
    string part;
    while (std::getline(parts, part, '/')) {
        const auto key = lower(part);
        if (part.empty() || part.size() > 64 || trim(part) != part ||
            !std::all_of(part.begin(), part.end(), [](char c) { return safeChar(c) || c == ' '; }) ||
            reserved.count(key) || key.rfind("memory card ", 0) == 0 || key.rfind("uuid_", 0) == 0)
            throw runtime_error("Unsafe folder name. Use a dedicated folder such as OpenCPN.");
    }
}

string xml(const string& text) {
    string result;
    for (unsigned char c : text) {
        if (c < 32 && c != '\t' && c != '\r' && c != '\n')
            throw runtime_error("A route or waypoint name contains an invalid control character.");
        switch (c) {
            case '&': result += "&amp;"; break;
            case '<': result += "&lt;"; break;
            case '>': result += "&gt;"; break;
            default: result += static_cast<char>(c);
        }
    }
    return result;
}

string gpx(const Route& route) {
    const auto name = trim(route.name);
    if (name.empty() || (route.waypointOnly ? route.points.size() != 1 : route.points.size() < 2))
        throw runtime_error("Select a named route with at least two points.");
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(9)
        << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
           "<gpx xmlns=\"http://www.topografix.com/GPX/1/1\" version=\"1.1\""
           " creator=\"SendToZeus\">\n";
    if (!route.waypointOnly) out << "<rte><name>" << xml(name) << "</name>\n";
    std::set<string> used;
    size_t index = 0;
    for (const auto& p : route.points) {
        ++index;
        if (!std::isfinite(p.lat) || std::abs(p.lat) > 90 ||
            !std::isfinite(p.lon) || std::abs(p.lon) > 180)
            throw runtime_error("Invalid coordinates at route point " + std::to_string(index) + ".");
        auto base = trim(p.name);
        if (base.empty()) {
            std::ostringstream fallback;
            fallback.imbue(std::locale::classic());
            fallback << "WP" << std::setfill('0') << std::setw(3) << index;
            base = fallback.str();
        }
        string label = base;
        for (size_t suffix = 2; !used.insert(lower(label)).second; ++suffix)
            label = base + "_" + std::to_string(suffix);
        out << (route.waypointOnly ? "<wpt" : "<rtept") << " lat=\"" << p.lat << "\" lon=\"" << p.lon << "\"><name>"
            << xml(label) << (route.waypointOnly ? "</name></wpt>\n" : "</name></rtept>\n");
        if (out.tellp() > 2000000 - 13)
            throw runtime_error("The GPX file exceeds the 2 MB limit.");
    }
    return out.str() + (route.waypointOnly ? "</gpx>\n" : "</rte></gpx>\n");
}

string filename(const string& name) {
    if (name.empty()) throw runtime_error("Select a named route.");
    string base;
    for (auto c : name) {
        if (base.size() >= 48) break;
        if (safeChar(c)) base += c;
        else if (!base.empty() && base.back() != '_') base += '_';
    }
    if (base.empty()) base = "Route";
    return base + ".gpx";
}

struct Buffer {
    string bytes;
    size_t limit = 0;
};

size_t receive(char* data, size_t size, size_t n, void* opaque) noexcept {
    auto& dst = *static_cast<Buffer*>(opaque);
    const auto count = size * n;
    if (count > dst.limit - dst.bytes.size()) return 0;
    try { dst.bytes.append(data, count); }
    catch (...) { return 0; }
    return count;
}

struct Reader {
    const string& bytes;
    size_t pos = 0;
};

size_t provide(char* data, size_t size, size_t n, void* opaque) noexcept {
    auto& src = *static_cast<Reader*>(opaque);
    auto count = (std::min)(src.bytes.size() - src.pos, size * n);
    std::copy_n(src.bytes.data() + src.pos, count, data);
    src.pos += count;
    return count;
}

bool validFile(const string& name) {
    if (lower(name)=="opencpn.tag" || name.empty() || name.front() == '.' || name.size() > 255 || name != trim(name) ||
        name.find_first_of("/\\*?[]\":<>|") != string::npos) return false;
    return std::none_of(name.begin(), name.end(), [](unsigned char ch) {
        return ch < 32 || ch == 127;
    });
}

struct Entry {
    char type;
    string name;
};

// GoFree uses Unix LIST -a with names containing spaces. NLST alone cannot
// distinguish ordinary directories and files from links into other storage.
std::vector<Entry> entries(const string& listing) {
    std::istringstream lines(listing);
    std::vector<Entry> result;
    string line;
    while (std::getline(lines, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line.rfind("total ", 0) == 0) continue;
        std::istringstream fields(line);
        fields.imbue(std::locale::classic());
        string mode, field, name;
        fields >> mode;
        for (int i = 0; i < 7; ++i) fields >> field;
        if (mode.size() < 10 || fields.get() != ' ' || !std::getline(fields, name) || name.empty())
            throw runtime_error("Cannot verify the format of the FTP folder listing.");
        if (mode.front() == 'l') name = name.substr(0, name.find(" -> "));
        result.push_back({mode.front(), name});
    }
    return result;
}

std::vector<string> regularFiles(const string& listing) {
    std::vector<string> files;
    for (const auto& entry : entries(listing)) {
        if (entry.type == '-' && validFile(entry.name)) files.push_back(entry.name);
    }
    std::sort(files.begin(), files.end());
    std::stable_partition(files.begin(), files.end(), [](const string& name) {
        return name.size() >= 4 && lower(name.substr(name.size()-4)) == ".gpx";
    });
    return files;
}

// Absence is represented by '\0'. Reject ambiguous names, including conflicts
// where one entry is a symlink and another only differs in letter case.
char typeOf(const string& listing, const string& name) {
    char type = 0;
    const auto key = lower(name);
    for (const auto& entry : entries(listing)) {
        if (lower(entry.name) != key) continue;
        if (type || entry.name != name)
            throw runtime_error("Ambiguous FTP name. Check spelling and letter case on the Zeus.");
        type = entry.type;
    }
    return type;
}

string nextCopy(const string& file, const string& listing) {
    const string prefix = file.substr(0, file.size() - 4) + "_";
    const string key = lower(prefix);
    unsigned highest = 0;
    for (const auto& entry : entries(listing)) {
        const auto candidate = lower(entry.name);
        if (candidate.rfind(key, 0) != 0 || candidate.size() < prefix.size() + 6 ||
            candidate.compare(candidate.size() - 4, 4, ".gpx")) continue;
        const auto digits = candidate.substr(prefix.size(), candidate.size() - prefix.size() - 4);
        if (digits.find_first_not_of(decimalDigits) != string::npos) continue;
        if (digits.size() > 9) throw runtime_error("Copy number too large. Rename the route.");
        highest = (std::max)(highest, static_cast<unsigned>(std::stoul(digits)));
    }
    if (highest == 999999999U) throw runtime_error("Copy number too large. Rename the route.");
    return prefix + (highest < 9 ? "0" : "") + std::to_string(highest + 1) + ".gpx";
}

enum class Action { none, createDir, deleteFile, replace };

struct RenameRejected : runtime_error {
    RenameRejected() : runtime_error("The Zeus rejected the FTP rename command.") {}
};

struct Control {
    string pwd;
    string name;
    string destination;
    Action action = Action::none;
    const Buffer* output = nullptr;
    bool greeted = false;
    bool changed = false;
    bool verified = false;
    bool transferring = false;
    bool listingDone = false;
    bool renameFrom = false;
    bool renameRejected = false;
    bool confirmed = false;
    bool failed = false;

    bool accept(const string& line) {
        if (failed) return false;
        if (line.rfind("220 ", 0) == 0) {
            greeted = line == "220 Welcome to GoFree FTP service.";
            return greeted;
        }
        if (!greeted) return false;
        if (listingDone) {
            // POSTQUOTE must explicitly confirm DELE or MKD. A generic 2xx
            // reply is not enough. Ignore the final QUIT during cleanup.
            if (confirmed || renameRejected) return true;
            if (action == Action::replace) {
                if (line.rfind("500 ", 0) == 0 || line.rfind("502 ", 0) == 0 ||
                    line.rfind("504 ", 0) == 0 || line.rfind("550 ", 0) == 0 ||
                    line.rfind("553 ", 0) == 0) {
                    renameRejected = true;
                    return true;
                }
                if (!renameFrom) {
                    renameFrom = line.rfind("350 ", 0) == 0;
                    return renameFrom;
                }
                confirmed = line.rfind("250 ", 0) == 0;
                return confirmed;
            }
            confirmed = action == Action::deleteFile ? line.rfind("250 ", 0) == 0
                                                     : line.rfind("257 ", 0) == 0;
            return confirmed;
        }
        if (!verified) {
            if (changed) {
                // PWD can include an RFC 959 explanatory message after the
                // quoted path, but never accept a path prefix or extra quote.
                verified = line == pwd || line.rfind(pwd + " ", 0) == 0;
                return verified;
            }
            if (line.rfind("250 ", 0) == 0) changed = true;
            // Initial login and automatic PWD are allowed. Never start data
            // transfer until the explicit CWD 250 and PWD 257 both matched.
            return line.rfind("227 ", 0) != 0 && line.rfind("229 ", 0) != 0 &&
                   line.rfind("150 ", 0) != 0 && line.rfind("125 ", 0) != 0;
        }
        if (action != Action::none && !transferring) {
            transferring = line.rfind("150 ", 0) == 0 || line.rfind("125 ", 0) == 0;
            return transferring || line.rfind("227 ", 0) == 0 || line.rfind("200 ", 0) == 0;
        }
        if (action != Action::none) {
            if (!output || line.rfind("226 ", 0) != 0) return false;
            // Check the final listing immediately before libcurl sends POSTQUOTE.
            const auto type = typeOf(output->bytes, name);
            listingDone = action == Action::createDir ? type == 0 : type == '-';
            if (action == Action::replace)
                listingDone = listingDone && typeOf(output->bytes, destination) == '-';
            return listingDone;
        }
        return true;
    }
};

size_t reply(char* data, size_t size, size_t n, void* opaque) noexcept {
    auto& state = *static_cast<Control*>(opaque);
    try {
        if (state.accept(trim(string(data, size * n)))) return size * n;
    } catch (...) {
        // A libcurl callback must never propagate a C++ exception.
    }
    state.failed = true;
    return 0;
}

class Ftp {
    using Easy = std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>;
    using Commands = std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)>;
    string url, target, cardSlot, cardRoot;
    Control control;
    Easy easy{curl_easy_init(), curl_easy_cleanup};

    template<typename T>
    void set(CURLoption option, T value) {
        if (curl_easy_setopt(easy.get(), option, value) != CURLE_OK)
            throw runtime_error("This version of libcurl does not support the required FTP settings.");
    }

    static void append(Commands& commands, const string& line) {
        auto* p = curl_slist_append(commands.get(), line.c_str());
        if (!p) throw runtime_error("Could not prepare FTP commands.");
        commands.release();
        commands.reset(p);
    }

    string perform(const string& path, const string& file = "", const string* payload = nullptr,
                   size_t limit = 4 * 1024 * 1024, Action action = Action::none,
                   const string& name = "", const string& destination = "") {
        Buffer output{{}, limit};
        Reader input{payload ? *payload : file};
        Commands commands{nullptr, curl_slist_free_all}, post{nullptr, curl_slist_free_all};
        append(commands, "CWD " + path);
        append(commands, "PWD");
        if (action == Action::deleteFile) append(post, "DELE " + name);
        if (action == Action::createDir) append(post, "MKD " + name);
        if (action == Action::replace) {
            append(post, "RNFR " + name);
            append(post, "RNTO " + destination);
        }
        const bool greeted = control.greeted;
        control = Control{};
        control.greeted = greeted;
        control.pwd = "257 \"" + path + "\"";
        control.action = action;
        control.name = name;
        control.destination = destination;
        control.output = &output;
        set(CURLOPT_QUOTE, commands.get());
        set(CURLOPT_POSTQUOTE, post.get());
        set(CURLOPT_URL, (url + file).c_str());
        set(CURLOPT_UPLOAD, payload ? 1L : 0L);
        set(CURLOPT_READDATA, &input);
        set(CURLOPT_WRITEDATA, &output);
        set(CURLOPT_CUSTOMREQUEST, file.empty() ? "LIST -a" : static_cast<const char*>(nullptr));
        if (payload) set(CURLOPT_INFILESIZE_LARGE, static_cast<curl_off_t>(payload->size()));
        auto result = curl_easy_perform(easy.get());
        control.output = nullptr;
        set(CURLOPT_POSTQUOTE, static_cast<curl_slist*>(nullptr));
        set(CURLOPT_QUOTE, static_cast<curl_slist*>(nullptr));
        if (result == CURLE_OPERATION_TIMEDOUT)
            throw runtime_error("Connection timed out. Check the destination before trying again.");
        if (!control.greeted)
            throw runtime_error("GoFree FTP is unavailable. Check your Zeus and network connection.");
        if (!control.verified)
            throw runtime_error("The Zeus did not confirm the requested folder. Check the folder path.");
        if (control.renameRejected && !control.failed) throw RenameRejected();
        if (action == Action::deleteFile && !control.confirmed && control.listingDone) {
            long code = 0;
            curl_easy_getinfo(easy.get(), CURLINFO_RESPONSE_CODE, &code);
            throw runtime_error("Delete not confirmed (FTP " + std::to_string(code) +
                                "). Check write access on the Zeus and refresh the folder.");
        }
        if (action != Action::none && (!control.confirmed || control.failed || result != CURLE_OK))
            throw runtime_error("The Zeus did not confirm the change. Refresh the folder before trying again.");
        if (control.failed || result != CURLE_OK)
            throw runtime_error(file.empty() ? "Could not read the FTP folder."
                : "Upload or verification failed. Do not import this file.");
        return output.bytes;
    }

    // GoFree maps a slot alias to a mounted volume. Never issue writes via
    // the alias, accept arbitrary link targets or fall back to another slot.
    string resolveCard() {
        const auto root = perform("/");
        const string slot = "Memory Card - " + cardSlot;
        if (typeOf(root, slot) != 'l')
            throw runtime_error("No memory card detected in slot " + cardSlot + ".");
        string volume;
        std::istringstream lines(root);
        string line;
        const string prefix = " " + slot + " -> ";
        while (std::getline(lines,line)) {
            const auto idx = line.find(prefix);
            if (idx == string::npos || line.front() != 'l') continue;
            const auto name = trim(line.substr(idx+prefix.size()));
            if (!volume.empty() || name.rfind("uuid_",0)!=0 || name.size()<6 || name.size()>45 ||
                name.find_first_not_of(mountChars,5)!=string::npos)
                throw runtime_error("Invalid card mount.");
            volume = "/" + name;
        }
        if (volume.empty() || (!cardRoot.empty() && volume != cardRoot))
            throw runtime_error("Card changed. Check the selected slot.");
        if (typeOf(perform(volume),"OpenCPN")!='d')
            throw runtime_error("Use a data card prepared with OpenCPN/OPENCPN.TAG. Never use a chart card.");
        const auto files = perform(volume + "/OpenCPN");
        if (typeOf(files,"OPENCPN.TAG")!='-' ||
            perform(volume + "/OpenCPN","OPENCPN.TAG",nullptr,64)!="OpenCPN data card v1\n")
            throw runtime_error("Data card marker missing or invalid. Never use a chart card.");
        return volume;
    }

    void verifyParents() {
        string path = "/";
        if (!cardSlot.empty()) {
            path = resolveCard();
            if (cardRoot.empty()) {
                cardRoot = path;
                target.replace(0,4,path);
            }
            if (target == path) return;
        }
        std::istringstream parts(target.substr(path=="/" ? 1 : path.size()+1));
        string part;
        while (std::getline(parts, part, '/')) {
            if (typeOf(perform(path), part) != 'd')
                throw runtime_error("Folder missing or unsafe. Check the destination or use Create Folder.");
            if (path.size() > 1) path += '/';
            path += part;
        }
    }

    // Only called with safe, generated names. Old contents stay in RAM.
    string readRegular(const string& file) {
        if (typeOf(list(), file) != '-')
            throw runtime_error("The original file is missing or is not a regular file.");
        return perform(target, file, nullptr, 2000000);
    }

    void cleanPart(const string& part) {
        try {
            if (typeOf(list(), part)) removeFile(part);
        } catch (const runtime_error&) {
            throw runtime_error("Could not confirm removal of the temporary file " + part +
                                ". Check the Zeus before trying again.");
        }
    }

    // An FTP timeout may occur after the server has already written data.
    // Never claim recovery unless the original bytes have been read back.
    [[noreturn]] void recover(const string& file, const string& original) {
        try {
            const auto type = typeOf(list(), file);
            if (type && type != '-') throw runtime_error("Unsafe destination.");
            if (!type || perform(target, file, nullptr, 2000000) != original) {
                if (typeOf(list(), file) != type) throw runtime_error("Destination changed.");
                perform(target, file, &original, 0);
                if (readRegular(file) != original) throw runtime_error("Recovery mismatch.");
            }
        } catch (const runtime_error&) {
            throw runtime_error("Replacement failed. Could not confirm recovery of " + file +
                                ". Check the Zeus and do not import the file.");
        }
        throw runtime_error("Replacement failed. The original file was verified on the Zeus.");
    }

    void replace(const string& file, const string& data) {
        string original;
        try {
            original = readRegular(file);
        } catch (const runtime_error&) {
            throw runtime_error("Cannot back up the original file in memory (2 MB limit). "
                                "Nothing was replaced. Use Keep Both.");
        }
        if (data == original) return;
        // A private staging name is never offered as a route or retained as a version.
        std::random_device random;
        string part = file + ".";
        for (int i = 0; i < 24; ++i) part += lowerHex[random() & 15];
        part += ".part";
        if (typeOf(list(), part)) throw runtime_error("Temporary name is in use. Try again.");
        try {
            perform(target, part, &data, 0);
            if (readRegular(part) != data)
                throw runtime_error("Temporary file verification failed. The original was not replaced.");
            if (readRegular(file) != original)
                throw runtime_error("The original file changed. Nothing was replaced.");
        } catch (const runtime_error&) {
            cleanPart(part);
            throw;
        }
        try {
            perform(target, "", nullptr, 4 * 1024 * 1024, Action::replace, part, file);
        } catch (const RenameRejected&) {
            // Some GoFree versions only implement STOR. Confirm the original
            // again after cleanup before allowing this explicitly requested write.
            cleanPart(part);
            if (readRegular(file) != original)
                throw runtime_error("The original file changed. Nothing was replaced.");
            try {
                perform(target, file, &data, 0);
            } catch (const runtime_error&) {
                recover(file, original);
            }
        } catch (const runtime_error&) {
            // RNTO may have succeeded even if its final reply was lost.
            cleanPart(part);
            recover(file, original);
        }
        try {
            if (readRegular(file) == data) return;
        } catch (const runtime_error&) {
            // Recovery below also checks that the target is still safe.
        }
        recover(file, original);
    }

public:
    Ftp(const string& host, const string& folder, long port = 21, bool parent = false)
        : url("ftp://" + host + "/") {
        validateTarget(host, folder);
        if (folder.rfind("/SD",0)==0) cardSlot = folder.substr(3,1);
        target = parent ? folder.substr(0, folder.rfind('/')) : folder;
        if (!easy) throw runtime_error("Could not initialize FTP.");
        set(CURLOPT_FTP_FILEMETHOD, static_cast<long>(CURLFTPMETHOD_NOCWD));
        set(CURLOPT_PORT, port);
        set(CURLOPT_PROXY, "");
        set(CURLOPT_FOLLOWLOCATION, 0L);
        set(CURLOPT_USERPWD, "anonymous:guest");
        set(CURLOPT_NOSIGNAL, 1L);
        set(CURLOPT_CONNECTTIMEOUT, 4L);
        set(CURLOPT_TIMEOUT, 10L);
        set(CURLOPT_FTP_USE_EPSV, 0L);
        set(CURLOPT_FTP_SKIP_PASV_IP, 1L);
        set(CURLOPT_HEADERFUNCTION, reply);
        set(CURLOPT_HEADERDATA, &control);
        set(CURLOPT_WRITEFUNCTION, receive);
        set(CURLOPT_READFUNCTION, provide);
    }

    string list() {
        verifyParents();
        return perform(target);
    }

    void removeFile(const string& name) {
        if (!validFile(name)) throw runtime_error("Invalid file name.");
        if (typeOf(list(), name) != '-')
            throw runtime_error("The selected file is missing or is not a regular file.");
        perform(target, "", nullptr, 4 * 1024 * 1024, Action::deleteFile, name);
        if (typeOf(perform(target), name))
            throw runtime_error("The file is still listed after deletion. Refresh the folder.");
    }

    void create(const string& name) {
        if (typeOf(list(), name))
            throw runtime_error("An entry with this name already exists.");
        perform(target, "", nullptr, 4 * 1024 * 1024, Action::createDir, name);
        if (typeOf(perform(target), name) != 'd')
            throw runtime_error("Could not verify the new folder on the Zeus.");
    }

    void send(const string& file, const string& data) {
        if (typeOf(list(), file))
            throw runtime_error("A file with this name already exists. Nothing was uploaded.");
        perform(target, file, &data, 0);
        if (perform(target, file, nullptr, data.size()) != data)
            throw runtime_error("Verification failed. The downloaded copy differs. Do not import the file.");
    }

    string uploadRoute(const Route& route, Conflict action) {
        const auto data = gpx(route);
        const auto base = filename_for(route);
        const auto listing = list();
        const auto type = typeOf(listing, base);
        if (type && type != '-') throw runtime_error("The destination is not a regular file.");
        if (action == Conflict::Replace) {
            if (!type) throw runtime_error("The original file is no longer present. Refresh and retry.");
            replace(base, data);
            return base;
        }
        if (type && action != Conflict::KeepBoth)
            throw runtime_error("This file already exists. Choose Replace or Keep Both.");
        const auto file = action == Conflict::KeepBoth ? nextCopy(base, listing) : base;
        send(file, data);
        return file;
    }
};
}  // namespace

void validate(const string& host, const string& folder) {
    validateTarget(host, folder);
}

std::vector<string> list_files(const string& host, const string& folder) {
    return regularFiles(Ftp(host, folder).list());
}

void create_folder(const string& host, const string& folder) {
    Ftp(host, folder, 21, true).create(folder.substr(folder.rfind('/') + 1));
}

void delete_file(const string& host, const string& folder, const string& filename) {
    Ftp(host, folder).removeFile(filename);
}

void check(const string& host, const string& folder) {
    Ftp(host, folder).list();
}

string filename_for(const Route& route) {
    return filename((route.waypointOnly ? "WP_" : "") + trim(route.name));
}

bool exists(const string& host, const string& folder, const string& file) {
    if (!validFile(file)) throw runtime_error("Invalid file name.");
    const auto type = typeOf(Ftp(host, folder).list(), file);
    if (type && type != '-') throw runtime_error("The destination is not a regular file.");
    return type == '-';
}

string upload(const string& host, const string& folder, const Route& route, Conflict action) {
    return Ftp(host, folder).uploadRoute(route, action);
}
}  // namespace zeus

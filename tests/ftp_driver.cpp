// SPDX-License-Identifier: CC0-1.0
// Standalone test executable. Including the implementation keeps the ephemeral
// loopback port and deterministic filename out of the public plugin interface.
#include "../src/transfer.cpp"
#include <cassert>
#include <iostream>
#include <limits>

namespace {
template<typename F>
void rejects(F fn) {
    try { fn(); }
    catch (const std::runtime_error&) { return; }
    throw std::logic_error("Expected request to fail");
}
}

int main(int argc, char** argv) {
    using namespace zeus;
    if (argc != 3 || curl_global_init(CURL_GLOBAL_DEFAULT)) return 1;
    try {
        const string host = "127.0.0.1", folder = "/userdata/OpenCPN";
        const long port = std::stol(argv[1]);
        const string action = argv[2];
        const Route route{"Ü & <Test>", {{0.1, -30, "abc"}, {0.2, -30.01, "ABC"},
                                         {0.3, -30.02, ""}}};
        for (auto bad : {"/", "/userdata/", "/userdata/../updaters", "/userdata/transfer",
                         "/userdata/upDaters", "/userdata/Logs", "/userdata//Foo",
                         "/userdata/OpenCPN\r\nDELE X", "/Memory Card - 1/OpenCPN",
                         "/userdata/Memory Card - 1", "/userdata/uuid_1234", "/userdata/OpenCPN/firmware",
                         "/userdata/OpenCPN%2fother", "/userdata/OpenCPN/..", "/userdata/Manuals"})
            rejects([&] { validate(host, bad); });
        validate(host, "/userdata/My Routes/New");
        for (auto bad : {"ftp://guest@host", "host:21", "a%2fb", "host@x", "x/y",
                         "host?query", "host#fragment", "host\\x", "127.1", "127.0.0.01", "2130706433",
                         "0x7f000001", "127.0.0.256", "0x7f.0.0.1", ".example", "host..tld"})
            rejects([&] { validate(bad, folder); });
        validate("ZEUS", folder);
        validate("zeus-9.example", folder);
        rejects([&] { gpx({"", route.points}); });
        rejects([&] { gpx({"Name", {{12, 0, "A"}}}); });
        rejects([&] { gpx({"Name", {{0, 0, "A"}, {0, 181, "B"}}}); });
        rejects([&] { gpx({"Name", {{0, 0, "A"}, {NAN, 1, "B"}}}); });
        assert(filename_for({" a/b\r\n", {}}) == "a_b.gpx");
        assert(filename_for({" a/b", {}}) == filename_for({" a?b", {}}));
        assert(filename_for({"Test", {}}) == "Test.gpx");
        assert(nextCopy("Test.gpx", "") == "Test_01.gpx");
        assert(nextCopy("Test.gpx", "-rw-r--r-- 1 ftp ftp 42 Dec 25 12:00 Test_99.gpx\n") == "Test_100.gpx");
        Route mark{"West", {{12, 0, "Café Pier & West"}}, true};
        assert(filename_for(mark) == "WP_West.gpx");
        auto data = gpx(mark);
        assert(data.find("<wpt ") != string::npos && data.find("<rte") == string::npos);
        assert(data.find("<name>Café Pier &amp; West</name></wpt>") != string::npos);
        mark.points.push_back({13,1,"B"});
        rejects([&] { gpx(mark); });
        for (auto bad : {"/SD1/", "/SD3/OpenCPN", "/SD2/../bad", "/SD1/transfer", "/uuid_1234/OpenCPN"})
            rejects([&] { validate(host,bad); });
        if (action.rfind("card-",0)==0) {
            Ftp card(host, action=="card-two" ? "/SD2/OpenCPN" : "/SD1/OpenCPN",port);
            auto upload = [&] { card.uploadRoute(route, Conflict::Fail); };
            if (action=="card-one" || action=="card-two") upload();
            else if (action=="card-create") Ftp(host,"/SD1/Routes",port,true).create("Routes");
            else rejects(upload);
            return 0;
        }
        assert(!validFile("OPENCPN.TAG"));
        Ftp ftp(host, folder, port);
        auto send = [&] { ftp.send("Test.gpx", gpx(route)); };
        if (action.rfind("version-", 0) == 0) {
            Route original{"Test", route.points};
            auto replace = [&] { ftp.uploadRoute(original, Conflict::Replace); };
            if (action == "version-first") {
                assert(ftp.uploadRoute(original, Conflict::Fail) == "Test.gpx");
            } else if (action == "version-existing") {
                rejects([&] { ftp.uploadRoute(original, Conflict::Fail); });
            } else if (action == "version-keep") {
                assert(ftp.uploadRoute(original, Conflict::KeepBoth) == "Test_01.gpx");
                assert(ftp.uploadRoute(original, Conflict::KeepBoth) == "Test_02.gpx");
            } else if (action == "version-gap") {
                assert(ftp.uploadRoute(original, Conflict::KeepBoth) == "Test_13.gpx");
            } else if (action == "version-rename" || action == "version-fallback" ||
                       action == "version-denied") {
                replace();
            } else if (action == "version-recovery-failed") {
                try { replace(); throw std::logic_error("Expected failure"); }
                catch (const std::runtime_error& e) {
                    assert(string(e.what()).find("Could not confirm recovery") != string::npos);
                }
            } else rejects(replace);
        } else if (action == "check") ftp.list();
        else if (action == "upload") send();
        else if (action == "create") {
            Ftp(host, "/userdata/New Routes", port, true).create("New Routes");
        } else if (action == "create-link") {
            rejects([&] { Ftp(host, "/userdata/New Routes", port, true).create("New Routes"); });
        } else if (action == "nested-link") {
            rejects([&] { Ftp(host, "/userdata/OpenCPN/Inside", port).send("Test.gpx", gpx(route)); });
        } else if (action.rfind("delete-", 0) == 0) {
            rejects([&] { ftp.removeFile("A File.txt"); });
        } else if (action == "manage") {
            const std::vector<string> expected{"Test.gpx", "A File.txt"};
            assert(regularFiles(ftp.list()) == expected);
            for (auto bad : {"../Test.gpx", "*.gpx", "Link", "Folder", "Test.gpx\nDELE X",
                             "Missing", "Test.gpx\r", "x/y"})
                rejects([&] { ftp.removeFile(bad); });
            ftp.removeFile("A File.txt");
        } else rejects(send);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 2;
    }
    curl_global_cleanup();
}

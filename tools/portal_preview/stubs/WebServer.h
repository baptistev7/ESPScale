#pragma once
#include "Arduino.h"
#include <functional>
#include <map>
enum HTTPMethod { HTTP_GET, HTTP_POST };
enum HTTPUploadStatus { UPLOAD_FILE_START, UPLOAD_FILE_WRITE, UPLOAD_FILE_END, UPLOAD_FILE_ABORTED };
struct HTTPUpload {
    HTTPUploadStatus status = UPLOAD_FILE_START;
    String filename;
    size_t totalSize = 0, currentSize = 0;
    uint8_t buf[1436];
};
// Serveur factice : les arguments de requête sont posés par le banc, la
// réponse est capturée dans `body` au lieu d'être envoyée.
class WebServer {
  public:
    explicit WebServer(int) {}
    std::map<std::string, std::string> args;
    String body;
    String arg(const char* n) { auto it = args.find(n); return it == args.end() ? String() : String(it->second); }
    bool hasArg(const char* n) { return args.count(n) != 0; }
    void send(int, const char*, const String& b) { body = b; }
    void sendHeader(const char*, const String&, bool = false) {}
    HTTPUpload up;
    HTTPUpload& upload() { return up; }
    void on(const char*, HTTPMethod, std::function<void()>) {}
    void on(const char*, HTTPMethod, std::function<void()>, std::function<void()>) {}
    void onNotFound(std::function<void()>) {}
    void begin() {}
    void stop() {}
    void handleClient() {}
};

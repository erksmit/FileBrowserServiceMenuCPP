//
// Created by erk on 22-11-2025.
//

#include "session.h"

#include <iostream>
#include <cpr/cpr.h>
#include <string>
#include <nlohmann/json.hpp>
#include <openssl/evp.h>

using namespace cpr;
using std::string;
using nlohmann::json;

constexpr int BUFFER_SIZE = 1024 * 1024 * 10;

struct context {
	string instanceUrl;
	string token;
};

Response post(const context& session, const string &url, const string &contentType, const ulong size, const std::optional<std::string>& body = std::nullopt) {
    std::cout << "POST " << url << " content: " << contentType << std::endl;
	Body content;
	if (body) {
		content = *body;
	}

	auto res = Post(
	Url {url},
	Header {{"X-auth", session.token}},
	Header {{"Content-Type", contentType}},
	Header {{"Upload-Length", std::to_string(size)}},
	content);
    return res;
}

Response head(const context& session, const string &url) {
	auto res = Head(
		Url{url},
		Header{{"X-auth", session.token}}
	);
	return res;
}

Response chunked_patch(const context& session, const string &url, const string &offset, const char* body) {
	auto res = Patch(
		Url {url},
		Header {{"X-auth", session.token}},
		Header {{"Content-Type", "application/offset+octet-stream"}},
		Header {{"Tus-Resumable", "1.0.0"}},
		Header {{"Upload-Offset", offset}},
		Body {body}
	);
	return res;
}

string share(const context& session, const string& file_url, const int expire_in_days) {
	json body;
	if (expire_in_days == 0) {
		body = {};
	} else {
		body = {
			{"expires", expire_in_days},
			{"password", ""},
			{"unit", "days"}
		};
	}

	const auto res = post(session, file_url, "text/plain", 0, body.dump());
	if (res.error.code != ErrorCode::OK) {
		//TODO: translate to c++: log.Fatalln("Error during share post:", err)
	}

	const auto response_body = json::parse(res.text, nullptr, false);
	const string hash = response_body["hash"];
	const string path = response_body["path"];
	const auto download_url = session.instanceUrl + "/api/public/dl/" + hash + static_cast<string>(util::urlEncode(path));

	std::cout << "Download link: " << download_url << std::endl;

	return download_url;
}

string getFileSha256(const string& path)
{
	std::ifstream file_stream(path, std::ios::in | std::ios::binary);
	EVP_MD_CTX* ctx = EVP_MD_CTX_new(); // Create a new digest context
	EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr);

	constexpr std::size_t buffer_size { 1 << 12 }; // 4 KB
	char file_buffer[buffer_size];

	while (file_stream.good()) {
		file_stream.read(file_buffer, buffer_size);
		EVP_DigestUpdate(ctx, file_buffer, file_stream.gcount());
	}

	unsigned char hash[EVP_MAX_MD_SIZE];
	unsigned int hashLen;
	EVP_DigestFinal_ex(ctx, hash, &hashLen);
	EVP_MD_CTX_free(ctx);
	file_stream.close();

	std::ostringstream os;
	os << std::hex << std::setfill('0');

	for (unsigned int i = 0; i < hashLen; ++i) {
		os << std::setw(2) << static_cast<unsigned int>(hash[i]);
	}

	return os.str();
}

string upload(const context& session, const string &file_path, const int expire_in_days) {
	const string file_name = std::filesystem::path(file_path).filename().string();
	const auto file_size = std::filesystem::file_size(file_path);
	const string sha256 = getFileSha256(file_path);
	const string remote_path = sha256 + "/" + file_name;
	const string url = session.instanceUrl + "/api/tus/" + remote_path + "?override=false";
	Response res = post(session, url, "application/json", file_size);

	const string url2 = session.instanceUrl + "/api/tus/" + remote_path;
	Response res2 = head(session, url2);

	string offset = "0";
	const auto buffer = new char[BUFFER_SIZE];
	ulong remaining_bytes = file_size;
	std::ifstream file_stream(file_path);
	do {
		file_stream.read(buffer, BUFFER_SIZE);
		const long read_bytes = file_stream.gcount();
		remaining_bytes -= read_bytes;
		std::printf("Uploading %ld bytes, %lu bytes remaining", read_bytes, remaining_bytes);

		const auto chunk_res = chunked_patch(session, session.instanceUrl + "/api/tus/" + remote_path, offset, buffer);

		offset = res.header["upload-offset"];

	} while (file_stream.good());

	const auto share_res = share(session, session.instanceUrl + "/api/share/" + remote_path, expire_in_days);
	return share_res;
}

context login(const string& instance_url, string username, string password) {
	const json body = {
		{"username", username},
		{"recaptcha", ""},
		{"password", password}
	};
	const Response res = Post(
		Url {instance_url + "/api/login"},
		Header {{"Content-Type", "application/json"}},
		Body {body.dump()}
	);

	const string token = res.text;
	context sesh = { instance_url, token };
	return sesh;
}
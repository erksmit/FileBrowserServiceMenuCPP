//
// Created by erk on 22-11-2025.
//

#include "session.h"

#include <iostream>
#include <cpr/cpr.h>
#include <string>
#include <nlohmann/json.hpp>

using namespace cpr;
using std::string;
using nlohmann::json;

constexpr int buffer = 1024 * 1024 * 10;

struct context {
    string instanceUrl;
    string token;
};

context SESSION;

Response post(const string &url, const string &contentType, const int size, const string &body) {
    std::cout << "POST " << url << " content: " << contentType << std::endl;
    Url cpr_url {url};
    Header auth {{"X-auth", SESSION.token}};
    Header content_type {{"Content-Type", contentType}};
    Header upload_length {{"Upload-Length", std::to_string(size)}};
	Body content{body};

    auto res = Post(cpr_url, auth, content_type, upload_length, content);
    return res;
}

Response head(const string &url) {
	auto cpr_url = Url{url};
	auto auth = Header{{"X-auth", SESSION.token}};
	auto res = Head(cpr_url, auth);
	return res;
}

Response chunked_patch(const string &url, const string &offset, std::vector<char> body) {
	Url cpr_url {url};
	Header auth {{"X-auth", SESSION.token}};
	Header content_type {{"Content-Type", "application/offset+octet-stream"}};
	Header tus_resumable {{"Tus-Resumable", "1.0.0"}};
	Header upload_offset {{"Upload-Offset", offset}};
	Body content{body.data()};

	auto res = Patch(
		cpr_url,
		auth,
		content_type,
		tus_resumable,
		upload_offset,
		content
	);
	return res;
}

string share(const string& file_url, const int expire_in_days) {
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

	const auto res = post(file_url, "text/plain", 0, body.dump());
	if (res.error.code != ErrorCode::OK) {
		//TODO: translate to c++: log.Fatalln("Error during share post:", err)
	}

	const auto response_body = json::parse(res.text, nullptr, false);
	const string hash = response_body["hash"];
	const string path = response_body["path"];
	const auto download_url = SESSION.instanceUrl + "/api/public/dl/" + hash + static_cast<string>(util::urlEncode(path));

	std::cout << "Download link: " << download_url << std::endl;

	return download_url;
}

/*
func (session *Session) Upload(filePath string, expireInDays int) (string, error) {
	fileName := filepath.Base(filePath)

	// Open file
	file, err := os.Open(filePath)
	if err != nil {
		return "", errors.New("Error opening file: " + err.Error())
	}
	defer file.Close()

	// Get file stats
	fileInfo, err := file.Stat()
	if err != nil {
		return "", errors.New("Error getting file stats: " + err.Error())
	}
	totalBytes := fileInfo.Size()

	// Calculate sha256 hash
	hasher := sha256.New()
	if _, err := io.Copy(hasher, file); err != nil {
		return "", errors.New("Error computing sha256: " + err.Error())
	}
	hash := hex.EncodeToString(hasher.Sum(nil))
	file.Seek(0, 0)

	remotePath := hash + "/" + fileName

	res, err := session.post(session.instanceUrl+"/api/tus/"+remotePath+"?override=false", "application/json", int(totalBytes), nil)
	if err != nil {
		return "", errors.New("Error during upload post: " + err.Error())
	}
	defer res.Body.Close()
	if res.StatusCode != 201 {
		// print body
		body, _ := io.ReadAll(res.Body)
		log.Println("Upload post response body:", string(body))
		// return error with status code
		return "", errors.New("During upload post: status code " + res.Status + " != 201")
	}

	res, err = session.head(session.instanceUrl + "/api/tus/" + remotePath)
	if err != nil {
		return "", errors.New("Error during upload head: " + err.Error())
	}
	defer res.Body.Close()
	if res.StatusCode != 200 {
		return "", errors.New("During upload head: status code " + res.Status + " != 200")
	}

	offset := "0"
	for {
		buffer := make([]byte, BUFFER)
		n, err := file.Read(buffer)
		if err != nil {
			if err == io.EOF {
				break
			}
			return "", errors.New("Error reading file: " + err.Error())
		}

		totalBytes -= int64(n)
		fmt.Println("Uploading", n, "bytes ("+strconv.Itoa(int(totalBytes)), "bytes remaining)")

		res, err := session.chunkedPatch(session.instanceUrl+"/api/tus/"+remotePath, offset, bytes.NewReader(buffer[:n]))
		if err != nil {
			return "", errors.New("Error during upload patch: " + err.Error())
		}
		if res.StatusCode != 204 {
			return "", errors.New("During upload patch: status code " + res.Status + " != 204")
		}
		offset = res.Header.Get("upload-offset")
		res.Body.Close()
	}

	return session.Share(session.instanceUrl+"/api/share/"+remotePath, expireInDays)
}

func Login(instanceUrl, username, password string) (*Session, error) {
	postBody, _ := json.Marshal(map[string]string{
		"username":  username,
		"recaptcha": "",
		"password":  password,
	})

	resp, err := http.Post(instanceUrl+"/api/login", "application/json", bytes.NewBuffer(postBody))
	if err != nil {
		log.Fatalln(err)
	}

	body, err := io.ReadAll(resp.Body)
	if err != nil {
		log.Fatalln(err)
	}

	sb := string(body)
	return &Session{instanceUrl: instanceUrl, token: sb}, nil
}*/
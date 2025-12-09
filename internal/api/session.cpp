//
// Created by erk on 22-11-2025.
//

#include "session.h"

#include <iostream>
#include <cpr/cpr.h>
#include <string>
using namespace cpr;


constexpr int buffer = 1024 * 1024 * 10;

struct Session {
    std::string instanceUrl;
    std::string token;
};

Session SESSION;

cpr::Response post(const std::string &url, const std::string &contentType, const int size) {
    std::cout << "POST " << url << " content: " << contentType << std::endl;
    auto cpr_url = cpr::Url{url};
    auto auth = cpr::Header{{"X-auth", SESSION.token}};
    auto content_type = cpr::Header{{"Content-Type", contentType}};
    auto upload_length = cpr::Header{{"Upload-Length", std::to_string(size)}};

    auto res = cpr::Post(cpr_url, auth, content_type, upload_length);
    return res;
}

cpr::Response head(const std::string &url) {
	auto cpr_url = cpr::Url{url};
	auto auth = cpr::Header{{"X-auth", SESSION.token}};
	auto res = cpr::Head(cpr_url, auth);
	return res;
}

cpr::Response chunked_patch(const std::string &url, const std::string &offset, std::vector<char> body) {
	cpr::Url cpr_url {url};
	cpr::Header auth {{"X-auth", SESSION.token}};
	cpr::Header content_type {{"Content-Type", "application/offset+octet-stream"}};
	cpr::Header tus_resumable {{"Tus-Resumable", "1.0.0"}};
	cpr::Header upload_offset {{"Upload-Offset", offset}};
	cpr::Body content{body.data()};

	auto res = cpr::Patch(
		cpr_url,
		auth,
		content_type,
		tus_resumable,
		upload_offset,
		content
	);
	return res;
}




func (session *Session) Share(fileUrl string, expireInDays int) (string, error) {

	postBody, _ := json.Marshal(map[string]string{
		"expires":  strconv.FormatInt(int64(expireInDays), 10),
		"password": "",
		"unit":     "days",
	})
	if expireInDays == 0 {
		postBody, _ = json.Marshal(map[string]string{})
	}

	res, err := session.post(fileUrl, "text/plain", 0, bytes.NewBuffer(postBody))
	if err != nil {
		log.Fatalln("Error during share post:", err)
	}
	defer res.Body.Close()

	body, err := io.ReadAll(res.Body)
	if err != nil {
		log.Fatalln(err)
	}

	var mapping map[string]interface{}
	err = json.Unmarshal(body, &mapping)
	if err != nil {
		log.Fatalln(err)
	}

	downloadUrl := session.instanceUrl + "/api/public/dl/" + mapping["hash"].(string) + url.QueryEscape(mapping["path"].(string))

	fmt.Println("Download link:", downloadUrl)
	return downloadUrl, nil
}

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
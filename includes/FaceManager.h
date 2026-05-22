#ifndef FACEMANAGER_H
#define FACEMANAGER_H

#include "protocol.h" 
#include "sql.h"
#include <string>
#include <vector>
#include <memory>

// 前向声明 SeetaFace 类
namespace seeta {
    namespace v2 {
        class FaceDetector;
        class FaceLandmarker;
        class FaceRecognizer;
    }
}

struct FaceSearchResult
{
    bool found;             // 是否找到了匹配的人脸
    std::string user_id;    // 匹配到的用户ID
    float similarity;       // 相似度
};

class FaceManager
{
public:
    FaceManager(SqlManager* sql);
    ~FaceManager();
    bool init(const std::string& model_path);
    ServiceResult addFace(const std::string& image_base64, const std::string& user_id);
    ServiceResult deleteFace(const std::string& user_id);
    ServiceResult updateFace(const std::string& user_id, const std::string& new_image_base64);
    ServiceResult searchFace(const std::string& image_base64);

private:
    SqlManager* sql_manager_;
    std::shared_ptr<seeta::v2::FaceDetector> face_detector_;
    std::shared_ptr<seeta::v2::FaceLandmarker> face_landmarker_;
    std::shared_ptr<seeta::v2::FaceRecognizer> face_recognizer_;
    bool is_initialized_;
};

#endif
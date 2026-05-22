#include "FaceManager.h"
#include <iostream>
#include "base64.h"
#include "sql.h"
#include "json.hpp"

// 引入 SeetaFace2 和 OpenCV
#include "seeta/FaceDetector.h"
#include "seeta/FaceLandmarker.h"
#include "seeta/FaceRecognizer.h"
#include <opencv2/opencv.hpp>

// 构造函数
FaceManager::FaceManager(SqlManager* sql)
    : sql_manager_(sql), is_initialized_(false)
{
    std::cout << "FaceManager 实例已创建。" << std::endl;
}

FaceManager::~FaceManager() {
    std::cout << "FaceManager 实例已销毁。" << std::endl;
}

// 初始化函数
bool FaceManager::init(const std::string& model_path) {
    std::cout << "正在初始化 FaceManager，模型路径: " << model_path << std::endl;
    
    try {
        // 初始化人脸检测器
        seeta::ModelSetting detector_setting;
        detector_setting.append(model_path + "/face_detector.sta");
        detector_setting.set_device(seeta::ModelSetting::CPU);
        face_detector_ = std::make_shared<seeta::v2::FaceDetector>(detector_setting);
        
        // 初始化关键点定位器
        seeta::ModelSetting landmarker_setting;
        landmarker_setting.append(model_path + "/face_landmarker_pts5.sta");
        landmarker_setting.set_device(seeta::ModelSetting::CPU);
        face_landmarker_ = std::make_shared<seeta::v2::FaceLandmarker>(landmarker_setting);
        
        // 初始化人脸识别器
        seeta::ModelSetting recognizer_setting;
        recognizer_setting.append(model_path + "/face_recognizer.sta");
        recognizer_setting.set_device(seeta::ModelSetting::CPU);
        face_recognizer_ = std::make_shared<seeta::v2::FaceRecognizer>(recognizer_setting);
        
        is_initialized_ = true;
        std::cout << "✅ FaceManager 初始化成功！" << std::endl;
        std::cout << "  - 人脸检测器: 已加载" << std::endl;
        std::cout << "  - 关键点定位: 已加载" << std::endl;
        std::cout << "  - 人脸识别器: 已加载" << std::endl;
        std::cout << "  - 特征维度: " << face_recognizer_->GetExtractFeatureSize() << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "❌ FaceManager 初始化失败: " << e.what() << std::endl;
        return false;
    }
}

ServiceResult FaceManager::addFace(const std::string& image_base64, const std::string& user_id) {
    std::cout << "==== 开始添加人脸 ====" << std::endl;
    std::cout << "用户ID: " << user_id << std::endl;
    std::cout << "Base64长度: " << image_base64.length() << std::endl;
    
    if (!is_initialized_) {
        return ServiceResult::Error(ServiceCode::InternalError, "FaceManager 未初始化。");
    }
    
    // 检查用户是否存在（外键约束要求）
    if (!sql_manager_->userExists(user_id)) {
        std::cerr << "❌ 用户不存在: " << user_id << std::endl;
        return ServiceResult::Error(ServiceCode::NotFound, "用户不存在，请先注册账号。");
    }
    std::cout << "✅ 用户验证通过: " << user_id << std::endl;
    
    try {
        // 1. Base64解码图片数据
        std::vector<unsigned char> image_data = base64_decode(image_base64);
        if (image_data.empty()) {
            std::cerr << "❌ Base64解码失败" << std::endl;
            return ServiceResult::Error(ServiceCode::InvalidInput, "无效的 base64 图片。");
        }
        std::cout << "✅ Base64解码成功，数据大小: " << image_data.size() << " 字节" << std::endl;
        
        // 2. 解码为OpenCV图片格式
        cv::Mat img = cv::imdecode(image_data, cv::IMREAD_COLOR);
        if (img.empty()) {
            std::cerr << "❌ 图片解码失败" << std::endl;
            return ServiceResult::Error(ServiceCode::InvalidInput, "无法解码图片数据。");
        }
        std::cout << "✅ 图片解码成功，尺寸: " << img.cols << "x" << img.rows << std::endl;
        
        // 3. 转换为BGR格式（SeetaFace需要）
        cv::Mat bgr_img;
        if (img.channels() == 4) {
            cv::cvtColor(img, bgr_img, cv::COLOR_BGRA2BGR);
        } else {
            bgr_img = img;
        }
        
        // 4. 转换为SeetaFace格式
        SeetaImageData seeta_img;
        seeta_img.width = bgr_img.cols;
        seeta_img.height = bgr_img.rows;
        seeta_img.channels = bgr_img.channels();
        seeta_img.data = bgr_img.data;

        // 5. 检测人脸
        std::cout << "🔍 正在检测人脸..." << std::endl;
        auto faces = face_detector_->detect(seeta_img);
        if (faces.size == 0) {
            std::cerr << "❌ 图片中未检测到人脸" << std::endl;
            return ServiceResult::Error(ServiceCode::NotFound, "图片中未检测到人脸。");
        }
        std::cout << "✅ 检测到 " << faces.size << " 个人脸" << std::endl;
        
        // 6. 标记人脸关键点
        std::cout << "📍 正在定位关键点..." << std::endl;
        SeetaRect face_rect = faces.data[0].pos;
        auto points = face_landmarker_->mark(seeta_img, face_rect);
        std::cout << "✅ 关键点定位成功" << std::endl;
        
        // 7. 提取人脸特征
        std::cout << "🧬 正在提取人脸特征..." << std::endl;
        int feature_size = face_recognizer_->GetExtractFeatureSize();
        std::vector<float> face_feature(feature_size);
        face_recognizer_->Extract(seeta_img, points.data(), face_feature.data());
        std::cout << "✅ 特征提取成功，特征维度: " << feature_size << std::endl;
        
        // 8. 存入数据库
        std::cout << "💾 正在保存到数据库..." << std::endl;
        if (!sql_manager_->addFaceFeature(user_id, face_feature)) {
            std::cerr << "❌ 数据库保存失败" << std::endl;
            return ServiceResult::Error(ServiceCode::InternalError, "人脸特征存储失败。");
        }
        
        std::cout << "✅ 人脸添加成功！用户: " << user_id << std::endl;
        std::cout << "===================" << std::endl;
        return ServiceResult::OK("人脸添加成功。");
        
    } catch (const std::exception& e) {
        std::cerr << "❌ 异常: " << e.what() << std::endl;
        return ServiceResult::Error(ServiceCode::InternalError, std::string("处理失败: ") + e.what());
    }
}

ServiceResult FaceManager::deleteFace(const std::string& user_id) {
    std::cout << "正在删除用户人脸: " << user_id << std::endl;
    
    if (sql_manager_->deleteFaceFeature(user_id)) {
        return ServiceResult::OK("Face deleted successfully.");
    } else {
        return ServiceResult::OK("Face deleted or did not exist.");
    }
}

ServiceResult FaceManager::updateFace(const std::string& user_id, const std::string& new_image_base64) {
    std::cout << "正在更新用户人脸: " << user_id << std::endl;
    // 直接调用 addFace 函数
    // 因为SQL使用了 ON DUPLICATE KEY UPDATE，所以它能自动处理更新逻辑
    return addFace(new_image_base64, user_id);
}

ServiceResult FaceManager::searchFace(const std::string& image_base64) {
    std::cout << "==== 开始人脸识别 ====" << std::endl;
    
    if (!is_initialized_) {
        return ServiceResult::Error(ServiceCode::InternalError, "FaceManager 未初始化。");
    }

    try {
        // 1. 提取待识别人脸的特征
        std::vector<unsigned char> image_data = base64_decode(image_base64);
        if (image_data.empty()) {
            return ServiceResult::Error(ServiceCode::InvalidInput, "无效的 base64 图片。");
        }
        
        cv::Mat img = cv::imdecode(image_data, cv::IMREAD_COLOR);
        if (img.empty()) {
            return ServiceResult::Error(ServiceCode::InvalidInput, "无法解码图片数据。");
        }
        
        // 转换为BGR格式
        cv::Mat bgr_img;
        if (img.channels() == 4) {
            cv::cvtColor(img, bgr_img, cv::COLOR_BGRA2BGR);
        } else {
            bgr_img = img;
        }
        
        SeetaImageData seeta_img;
        seeta_img.width = bgr_img.cols;
        seeta_img.height = bgr_img.rows;
        seeta_img.channels = bgr_img.channels();
        seeta_img.data = bgr_img.data;

        std::cout << "🔍 正在检测人脸..." << std::endl;
        auto faces = face_detector_->detect(seeta_img);
        if (faces.size == 0) {
            std::cerr << "❌ 图片中未检测到人脸" << std::endl;
            return ServiceResult::Error(ServiceCode::NotFound, "图片中未检测到人脸。");
        }
        std::cout << "✅ 检测到 " << faces.size << " 个人脸" << std::endl;
        
        SeetaRect face_rect = faces.data[0].pos;
        auto points = face_landmarker_->mark(seeta_img, face_rect);
        
        std::cout << "🧬 正在提取人脸特征..." << std::endl;
        int feature_size = face_recognizer_->GetExtractFeatureSize();
        std::vector<float> unknown_feature(feature_size);
        face_recognizer_->Extract(seeta_img, points.data(), unknown_feature.data());
        std::cout << "✅ 特征提取成功" << std::endl;

        // 2. 从数据库获取所有已注册的人脸特征
        std::cout << "📚 正在从数据库加载已注册人脸..." << std::endl;
        std::map<std::string, std::vector<float>> all_features;
        if (!sql_manager_->getAllFaceFeatures(all_features)) {
            return ServiceResult::Error(ServiceCode::InternalError, "从数据库获取人脸特征失败。");
        }
        
        if (all_features.empty()) {
            std::cout << "⚠️  数据库中没有已注册的人脸" << std::endl;
            return ServiceResult::Error(ServiceCode::NotFound, "数据库中未注册人脸。");
        }
        std::cout << "✅ 加载了 " << all_features.size() << " 个已注册人脸" << std::endl;

        // 3. 遍历数据库中的特征，进行比对
        const float SIMILARITY_THRESHOLD = 0.62f; // SeetaFace推荐阈值
        float max_similarity = 0.0f;
        std::string matched_user_id = "";

        std::cout << "🔬 正在进行人脸比对..." << std::endl;
        for (const auto& pair : all_features) {
            const std::string& user_id = pair.first;
            const std::vector<float>& known_feature = pair.second;
            float current_similarity = face_recognizer_->CalculateSimilarity(unknown_feature.data(), known_feature.data());
            std::cout << "  - " << user_id << ": 相似度 " << current_similarity << std::endl;
            
            if (current_similarity > max_similarity) {
                max_similarity = current_similarity;
                matched_user_id = user_id;
            }
        }

        // 4. 判断是否找到匹配项
        if (max_similarity >= SIMILARITY_THRESHOLD) {
            std::cout << "✅ 识别成功！匹配用户: " << matched_user_id << "，相似度: " << max_similarity << std::endl;
            std::cout << "===================" << std::endl;
            
            nlohmann::json data;
            data["user_id"] = matched_user_id;
            data["similarity"] = max_similarity;
            return ServiceResult::OK("找到匹配用户。", data);
        } else {
            std::cout << "❌ 未找到匹配的人脸（最高相似度: " << max_similarity << " < " << SIMILARITY_THRESHOLD << "）" << std::endl;
            std::cout << "===================" << std::endl;
            return ServiceResult::Error(ServiceCode::NotFound, "未找到匹配的人脸。");
        }
        
    } catch (const std::exception& e) {
        std::cerr << "❌ 异常: " << e.what() << std::endl;
        return ServiceResult::Error(ServiceCode::InternalError, std::string("处理失败: ") + e.what());
    }
}

// dicom_data_provider.h
// ============================================================================
// platform::dicom 的门面（模块最上层）：管理 Echo / Find / Store / Mpps
// 四个服务类，业务代码（工程的 DataProvider）只需要本类。
// 用法：
//   platform::dicom::DicomDataProvider dicom;
//   dicom.Init("127.0.0.1", 4242, "DCMTK_CLIENT", "ORTHANC", 30, "");
//   Json::Value result;
//   bool ok = dicom.Test(&result);
// 职责：
//   1. 持有 ClientConfig（PACS / Worklist / MPPS 三套端点 + 运行参数）
//   2. 每个业务方法按需构造对应服务类，执行后把返回的 JSON 文本
//      解析成 Json::Value（顶层自带 success 字段）
// ============================================================================

#ifndef PLATFORM_DICOM_DATA_PROVIDER_H_
#define PLATFORM_DICOM_DATA_PROVIDER_H_

#include <string>
#include <vector>

#include "dicom_types.h"

// 前置声明 jsoncpp 的 Json::Value（完整定义由使用方的 <json/json.h> 提供）。
namespace Json {
class Value;
}  // namespace Json

namespace platform::dicom {

class DicomDataProvider {
 public:
  // PACS 端点 + 运行参数（超时、DCMTK exe 目录）。
  void Init(const std::string& host, int port,
            const std::string& local_aet, const std::string& peer_aet,
            int timeout_seconds, const std::string& dcmtk_bin_dir);

  // Worklist（RIS）端点；留空 / 0 自动回退 PACS。
  void InitWorklist(const std::string& host, int port,
                    const std::string& local_aet,
                    const std::string& peer_aet);

  // MPPS（RIS）端点；留空 / 0 先回退 Worklist，再回退 PACS。
  void InitMpps(const std::string& host, int port,
                const std::string& local_aet, const std::string& peer_aet);

  // 以下方法统一：返回是否成功，结果 JSON（顶层带 success）写入 result。
  bool Test(Json::Value* result) const;
  bool FindStudies(const std::string& patient_id, Json::Value* result) const;
  bool Find(const FindQuery& query, Json::Value* result) const;
  bool Store(const std::vector<std::string>& paths, Json::Value* result) const;
  bool WorklistFind(const WorklistQuery& query, Json::Value* result) const;
  bool MppsStart(const MppsStartRequest& request, Json::Value* result) const;
  bool MppsFinish(const MppsFinishRequest& request, Json::Value* result) const;

 private:
  // 解析服务类返回的 JSON 文本并写入 result；成败以 success 字段为准。
  static bool ParseResult(std::string json_text, Json::Value* result);

  ClientConfig config_;
};

}  // namespace platform::dicom

#endif  // PLATFORM_DICOM_DATA_PROVIDER_H_

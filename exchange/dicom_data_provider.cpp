// dicom_data_provider.cpp
// ============================================================================
// platform::dicom 门面的实现：配置转发 + 服务类调用 + JSON 解析。
// 注意：类 Find / Store 与成员函数同名（Find、Store），
// 方法体内构造服务类时一律写全 platform::dicom::Find / Store 避免被成员名遮挡。
// ============================================================================

#include "dicom_data_provider.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <json/json.h>

#include "dicom_echo.h"
#include "dicom_find.h"
#include "dicom_mpps.h"
#include "dicom_store.h"

namespace platform::dicom {

void DicomDataProvider::Init(const std::string& host, int port,
                             const std::string& local_aet,
                             const std::string& peer_aet,
                             int timeout_seconds,
                             const std::string& dcmtk_bin_dir) {
  config_.host = host;
  config_.port = port;
  config_.local_aet = local_aet;
  config_.peer_aet = peer_aet;
  config_.timeout_seconds = timeout_seconds;
  config_.dcmtk_bin_dir = dcmtk_bin_dir;
}

void DicomDataProvider::InitWorklist(const std::string& host, int port,
                                     const std::string& local_aet,
                                     const std::string& peer_aet) {
  config_.worklist_host = host;
  config_.worklist_port = port;
  config_.worklist_local_aet = local_aet;
  config_.worklist_peer_aet = peer_aet;
}

void DicomDataProvider::InitMpps(const std::string& host, int port,
                                 const std::string& local_aet,
                                 const std::string& peer_aet) {
  config_.mpps_host = host;
  config_.mpps_port = port;
  config_.mpps_local_aet = local_aet;
  config_.mpps_peer_aet = peer_aet;
}

bool DicomDataProvider::Test(Json::Value* result) const {
  return ParseResult(Echo(config_).Test(), result);
}

bool DicomDataProvider::FindStudies(const std::string& patient_id,
                                    Json::Value* result) const {
  StudyFindQuery query;
  query.SetPatientId(patient_id);
  return ParseResult(platform::dicom::Find(config_).Query(query), result);
}

bool DicomDataProvider::Find(const FindQuery& query,
                             Json::Value* result) const {
  return ParseResult(platform::dicom::Find(config_).Query(query), result);
}

bool DicomDataProvider::Store(const std::vector<std::string>& paths,
                              Json::Value* result) const {
  return ParseResult(platform::dicom::Store(config_).Send(paths), result);
}

bool DicomDataProvider::WorklistFind(const WorklistQuery& query,
                                     Json::Value* result) const {
  return ParseResult(platform::dicom::Find(config_).Worklist(query), result);
}

bool DicomDataProvider::MppsStart(const MppsStartRequest& request,
                                  Json::Value* result) const {
  return ParseResult(Mpps(config_).Start(request), result);
}

bool DicomDataProvider::MppsFinish(const MppsFinishRequest& request,
                                   Json::Value* result) const {
  return ParseResult(Mpps(config_).Finish(request), result);
}

bool DicomDataProvider::ParseResult(std::string json_text,
                                    Json::Value* result) {
  Json::CharReaderBuilder builder;
  std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
  std::string parse_errors;
  const bool parsed = reader->parse(
      json_text.data(), json_text.data() + json_text.size(), result,
      &parse_errors);
  if (!parsed) {
    *result = Json::Value(Json::objectValue);
    (*result)["success"] = false;
    (*result)["message"] =
        "failed to parse the adapter JSON: " + parse_errors;
    return false;
  }
  return result->get("success", false).asBool();
}

}  // namespace platform::dicom

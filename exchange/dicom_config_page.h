// dicom_config_page.h
// DICOM 配置页：编辑连接参数（ip/port/AET/超时/DCMTK 目录），
// 保存/加载 JSON 配置，并通过四个按钮调用 DataProvider 的 DICOM 接口，
// 返回的 JSON 格式化显示在右侧文本框。

#ifndef DICOM_CONFIG_PAGE_H_
#define DICOM_CONFIG_PAGE_H_

#include <QWidget>

#include <json/json.h>

#include "dcmtk_client.h"

class QComboBox;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

class DataProvider;

class DicomConfigPage : public QWidget {
  Q_OBJECT

 public:
  explicit DicomConfigPage(DataProvider* data_provider,
                           QWidget* parent = nullptr);

 private slots:
  void OnSaveConfig();
  void OnTestClicked();
  void OnFindStudiesClicked();
  void OnFindClicked();
  void OnStoreClicked();
  void OnBrowseStorePath();
  void OnBrowseBinDir();

 private:
  void BuildUi();
  void LoadConfig();
  void ApplyConfigToProvider();
  void SetBusy(bool busy);
  void AppendResult(const QString& title, bool ok, const Json::Value& result);
  QString ConfigFilePath() const;

  DataProvider* data_provider_;

  // 连接配置
  QLineEdit* host_edit_;
  QSpinBox* port_spin_;
  QLineEdit* local_aet_edit_;
  QLineEdit* peer_aet_edit_;
  QSpinBox* timeout_spin_;
  QLineEdit* bin_dir_edit_;

  // 查询条件
  QComboBox* level_combo_;
  QLineEdit* patient_id_edit_;
  QLineEdit* patient_name_edit_;
  QLineEdit* study_uid_edit_;
  QLineEdit* series_uid_edit_;

  // 推送
  QLineEdit* store_path_edit_;

  // 结果输出
  QPlainTextEdit* output_edit_;

  // 操作按钮（忙时统一禁用）
  QPushButton* test_button_;
  QPushButton* find_studies_button_;
  QPushButton* find_button_;
  QPushButton* store_button_;
  QPushButton* save_button_;
};

#endif  // DICOM_CONFIG_PAGE_H_

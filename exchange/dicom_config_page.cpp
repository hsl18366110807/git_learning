#include "dicom_config_page.h"

#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QFile>
#include <QFileDialog>
#include <QFont>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTime>
#include <QVBoxLayout>

#include "DataProvider.h"  // 按工程实际头文件名修改

namespace {

// Json::Value -> 带缩进的 JSON 文本
QString JsonToText(const Json::Value& value) {
  Json::StreamWriterBuilder builder;
  builder["indentation"] = "  ";
  return QString::fromStdString(Json::writeString(builder, value));
}

}  // namespace

DicomConfigPage::DicomConfigPage(DataProvider* data_provider, QWidget* parent)
    : QWidget(parent), data_provider_(data_provider) {
  BuildUi();
  LoadConfig();
}

void DicomConfigPage::BuildUi() {
  // —— 连接配置 ——
  host_edit_ = new QLineEdit(this);
  port_spin_ = new QSpinBox(this);
  port_spin_->setRange(1, 65535);
  port_spin_->setValue(4242);
  local_aet_edit_ = new QLineEdit(this);
  peer_aet_edit_ = new QLineEdit(this);
  timeout_spin_ = new QSpinBox(this);
  timeout_spin_->setRange(1, 300);
  timeout_spin_->setSuffix(tr(" 秒"));
  timeout_spin_->setValue(30);

  bin_dir_edit_ = new QLineEdit(this);
  bin_dir_edit_->setPlaceholderText(
      tr("留空则自动探测（或设置环境变量 DCMTK_BIN_DIR）"));
  auto* browse_bin_button = new QPushButton(tr("浏览…"), this);

  auto* bin_dir_row = new QHBoxLayout;
  bin_dir_row->addWidget(bin_dir_edit_);
  bin_dir_row->addWidget(browse_bin_button);

  auto* config_form = new QFormLayout;
  config_form->addRow(tr("主机 IP"), host_edit_);
  config_form->addRow(tr("端口"), port_spin_);
  config_form->addRow(tr("本地 AET"), local_aet_edit_);
  config_form->addRow(tr("对方 AET"), peer_aet_edit_);
  config_form->addRow(tr("超时时间"), timeout_spin_);
  config_form->addRow(tr("DCMTK 目录"), bin_dir_row);

  save_button_ = new QPushButton(tr("保存配置"), this);

  auto* config_group = new QGroupBox(tr("连接配置"), this);
  auto* config_layout = new QVBoxLayout(config_group);
  config_layout->addLayout(config_form);
  config_layout->addWidget(save_button_, 0, Qt::AlignRight);

  // —— 查询条件 ——
  level_combo_ = new QComboBox(this);
  level_combo_->addItems({tr("患者 PATIENT"), tr("检查 STUDY"),
                          tr("序列 SERIES"), tr("影像 IMAGE")});

  patient_id_edit_ = new QLineEdit(this);
  patient_name_edit_ = new QLineEdit(this);
  patient_name_edit_->setPlaceholderText(tr("支持通配符，如 TEST*"));
  study_uid_edit_ = new QLineEdit(this);
  series_uid_edit_ = new QLineEdit(this);

  auto* query_form = new QFormLayout;
  query_form->addRow(tr("查询级别"), level_combo_);
  query_form->addRow(tr("患者 ID"), patient_id_edit_);
  query_form->addRow(tr("患者姓名"), patient_name_edit_);
  query_form->addRow(tr("StudyInstanceUID"), study_uid_edit_);
  query_form->addRow(tr("SeriesInstanceUID"), series_uid_edit_);

  test_button_ = new QPushButton(tr("连通测试 C-ECHO"), this);
  find_studies_button_ = new QPushButton(tr("按患者 ID 查检查"), this);
  find_button_ = new QPushButton(tr("执行查询"), this);

  auto* query_buttons = new QHBoxLayout;
  query_buttons->addWidget(test_button_);
  query_buttons->addWidget(find_studies_button_);
  query_buttons->addWidget(find_button_);
  query_buttons->addStretch();

  auto* query_group = new QGroupBox(tr("查询 / 测试"), this);
  auto* query_layout = new QVBoxLayout(query_group);
  query_layout->addLayout(query_form);
  query_layout->addLayout(query_buttons);

  // —— 影像推送 ——
  store_path_edit_ = new QLineEdit(this);
  store_path_edit_->setPlaceholderText(
      tr("DICOM 文件或目录（目录会递归），也可手动粘贴文件路径"));
  auto* browse_store_button = new QPushButton(tr("浏览…"), this);
  store_button_ = new QPushButton(tr("推送影像 C-STORE"), this);

  auto* store_row = new QHBoxLayout;
  store_row->addWidget(store_path_edit_, 1);
  store_row->addWidget(browse_store_button);
  store_row->addWidget(store_button_);

  auto* store_group = new QGroupBox(tr("影像推送"), this);
  auto* store_layout = new QVBoxLayout(store_group);
  store_layout->addLayout(store_row);

  // —— 结果输出 ——
  output_edit_ = new QPlainTextEdit(this);
  output_edit_->setReadOnly(true);
  output_edit_->setLineWrapMode(QPlainTextEdit::NoWrap);
  QFont mono("Consolas");
  mono.setStyleHint(QFont::Monospace);
  output_edit_->setFont(mono);

  auto* output_group = new QGroupBox(tr("返回结果（JSON）"), this);
  auto* output_layout = new QVBoxLayout(output_group);
  output_layout->addWidget(output_edit_);

  // —— 整体布局：左列配置/查询/推送，右侧结果 ——
  auto* left = new QVBoxLayout;
  left->addWidget(config_group);
  left->addWidget(query_group);
  left->addWidget(store_group);
  left->addStretch();

  auto* main_layout = new QHBoxLayout(this);
  main_layout->addLayout(left, 0);
  main_layout->addWidget(output_group, 1);

  connect(save_button_, &QPushButton::clicked, this,
          &DicomConfigPage::OnSaveConfig);
  connect(test_button_, &QPushButton::clicked, this,
          &DicomConfigPage::OnTestClicked);
  connect(find_studies_button_, &QPushButton::clicked, this,
          &DicomConfigPage::OnFindStudiesClicked);
  connect(find_button_, &QPushButton::clicked, this,
          &DicomConfigPage::OnFindClicked);
  connect(store_button_, &QPushButton::clicked, this,
          &DicomConfigPage::OnStoreClicked);
  connect(browse_store_button, &QPushButton::clicked, this,
          &DicomConfigPage::OnBrowseStorePath);
  connect(browse_bin_button, &QPushButton::clicked, this,
          &DicomConfigPage::OnBrowseBinDir);
}

QString DicomConfigPage::ConfigFilePath() const {
  return QCoreApplication::applicationDirPath() + "/dicom_config.json";
}

void DicomConfigPage::LoadConfig() {
  // 默认值
  host_edit_->setText("localhost");
  port_spin_->setValue(4242);
  local_aet_edit_->setText("DCMTK_CLIENT");
  peer_aet_edit_->setText("ORTHANC");
  timeout_spin_->setValue(30);

  QFile file(ConfigFilePath());
  if (!file.open(QIODevice::ReadOnly)) return;

  const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
  if (!doc.isObject()) return;
  const QJsonObject obj = doc.object();
  host_edit_->setText(obj.value("host").toString(host_edit_->text()));
  port_spin_->setValue(obj.value("port").toInt(port_spin_->value()));
  local_aet_edit_->setText(
      obj.value("local_aet").toString(local_aet_edit_->text()));
  peer_aet_edit_->setText(
      obj.value("peer_aet").toString(peer_aet_edit_->text()));
  timeout_spin_->setValue(
      obj.value("timeout_seconds").toInt(timeout_spin_->value()));
  bin_dir_edit_->setText(obj.value("dcmtk_bin_dir").toString());
}

void DicomConfigPage::OnSaveConfig() {
  QJsonObject obj;
  obj["host"] = host_edit_->text().trimmed();
  obj["port"] = port_spin_->value();
  obj["local_aet"] = local_aet_edit_->text().trimmed();
  obj["peer_aet"] = peer_aet_edit_->text().trimmed();
  obj["timeout_seconds"] = timeout_spin_->value();
  obj["dcmtk_bin_dir"] = bin_dir_edit_->text().trimmed();

  QFile file(ConfigFilePath());
  if (!file.open(QIODevice::WriteOnly)) {
    QMessageBox::warning(this, tr("保存失败"),
                         tr("无法写入 %1").arg(ConfigFilePath()));
    return;
  }
  file.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
  output_edit_->appendPlainText(tr("配置已保存到 %1").arg(ConfigFilePath()));
}

void DicomConfigPage::ApplyConfigToProvider() {
  data_provider_->InitDicom(
      host_edit_->text().trimmed().toStdString(), port_spin_->value(),
      local_aet_edit_->text().trimmed().toStdString(),
      peer_aet_edit_->text().trimmed().toStdString(), timeout_spin_->value(),
      bin_dir_edit_->text().trimmed().toStdString());
}

void DicomConfigPage::OnTestClicked() {
  ApplyConfigToProvider();
  Json::Value result;
  SetBusy(true);
  const bool ok = data_provider_->DicomTest(&result);
  SetBusy(false);
  AppendResult(tr("连通测试 C-ECHO"), ok, result);
}

void DicomConfigPage::OnFindStudiesClicked() {
  ApplyConfigToProvider();
  Json::Value result;
  SetBusy(true);
  const bool ok = data_provider_->DicomFindStudies(
      patient_id_edit_->text().trimmed().toStdString(), &result);
  SetBusy(false);
  AppendResult(tr("查询检查 STUDY 级"), ok, result);
}

void DicomConfigPage::OnFindClicked() {
  const std::string patient_id =
      patient_id_edit_->text().trimmed().toStdString();
  const std::string patient_name =
      patient_name_edit_->text().trimmed().toStdString();
  const std::string study_uid =
      study_uid_edit_->text().trimmed().toStdString();
  const std::string series_uid =
      series_uid_edit_->text().trimmed().toStdString();
  const int level = level_combo_->currentIndex();  // 0患者 1检查 2序列 3影像

  if (level >= 2 && study_uid.empty()) {
    QMessageBox::warning(this, tr("缺少条件"),
                         tr("序列/影像级查询需要填写 StudyInstanceUID"));
    return;
  }
  if (level == 3 && series_uid.empty()) {
    QMessageBox::warning(this, tr("缺少条件"),
                         tr("影像级查询需要填写 SeriesInstanceUID"));
    return;
  }

  ApplyConfigToProvider();
  Json::Value result;
  bool ok = false;

  SetBusy(true);
  if (level == 0) {
    dcmtk_adapter::PatientFindQuery query;
    if (!patient_name.empty()) query.SetPatientName(patient_name);
    if (!patient_id.empty()) query.SetPatientId(patient_id);
    ok = data_provider_->DicomFind(query, &result);
  } else if (level == 1) {
    dcmtk_adapter::StudyFindQuery query;
    if (!patient_id.empty()) query.SetPatientId(patient_id);
    ok = data_provider_->DicomFind(query, &result);
  } else if (level == 2) {
    dcmtk_adapter::SeriesFindQuery query(study_uid);
    ok = data_provider_->DicomFind(query, &result);
  } else {
    dcmtk_adapter::ImageFindQuery query(study_uid, series_uid);
    ok = data_provider_->DicomFind(query, &result);
  }
  SetBusy(false);

  AppendResult(tr("查询 %1").arg(level_combo_->currentText()), ok, result);
}

void DicomConfigPage::OnStoreClicked() {
  const QString path = store_path_edit_->text().trimmed();
  if (path.isEmpty()) {
    QMessageBox::warning(this, tr("缺少路径"),
                         tr("请选择或输入要推送的 DICOM 文件/目录"));
    return;
  }
  ApplyConfigToProvider();
  Json::Value result;
  SetBusy(true);
  const bool ok = data_provider_->DicomStore(path.toStdString(), &result);
  SetBusy(false);
  AppendResult(tr("推送影像 C-STORE"), ok, result);
}

void DicomConfigPage::OnBrowseStorePath() {
  const QString dir = QFileDialog::getExistingDirectory(
      this, tr("选择 DICOM 目录（单个文件请直接粘贴路径）"));
  if (!dir.isEmpty()) store_path_edit_->setText(dir);
}

void DicomConfigPage::OnBrowseBinDir() {
  const QString dir =
      QFileDialog::getExistingDirectory(this, tr("选择 DCMTK bin 目录"));
  if (!dir.isEmpty()) bin_dir_edit_->setText(dir);
}

void DicomConfigPage::SetBusy(bool busy) {
  test_button_->setEnabled(!busy);
  find_studies_button_->setEnabled(!busy);
  find_button_->setEnabled(!busy);
  store_button_->setEnabled(!busy);
  save_button_->setEnabled(!busy);

  if (busy) {
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QApplication::processEvents();  // 先把"忙"状态刷到界面上
  } else {
    QApplication::restoreOverrideCursor();
  }
}

void DicomConfigPage::AppendResult(const QString& title, bool ok,
                                   const Json::Value& result) {
  const QString stamp = QTime::currentTime().toString("HH:mm:ss");
  output_edit_->appendPlainText(QString("[%1] %2 —— %3\n%4\n")
                                    .arg(stamp)
                                    .arg(title)
                                    .arg(ok ? tr("成功") : tr("失败"))
                                    .arg(JsonToText(result)));
}

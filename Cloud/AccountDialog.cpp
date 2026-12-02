#include "AccountDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QPixmap>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QSet>
#include <QApplication>

AccountDialog::AccountDialog(FirebaseManager* firebase,
                             const QString& localPresetsDir,
                             const QString& currentPresetName,
                             int initialTab,
                             bool focusSaveField,
                             QWidget* parent)
    : QDialog(parent)
    , m_firebase(firebase)
    , m_localPresetsDir(localPresetsDir)
{
    setWindowTitle("Пресеты и аккаунт");
    setMinimumSize(460, 440);
    setModal(false);

    m_cloudSyncedIcon = createCloudIcon(true);
    m_cloudOfflineIcon = createCloudIcon(false);

    setupUI();

    QSettings settings("PrimalSynth", "SynthDemo");
    m_loginEmailEdit->setText(settings.value("account/lastEmail").toString());

    connect(m_firebase, &FirebaseManager::authSuccess, this, &AccountDialog::onAuthSuccess);
    connect(m_firebase, &FirebaseManager::authError, this, &AccountDialog::onAuthError);
    connect(m_firebase, &FirebaseManager::signedOut, this, &AccountDialog::onSignedOut);
    connect(m_firebase, &FirebaseManager::accountDeleted, this, &AccountDialog::onAccountDeleted);

    connect(m_firebase, &FirebaseManager::presetsLoaded, this, &AccountDialog::onPresetsLoaded);
    connect(m_firebase, &FirebaseManager::presetSaved, this, &AccountDialog::onPresetSaved);
    connect(m_firebase, &FirebaseManager::presetDeleted, this, &AccountDialog::onPresetDeleted);
    connect(m_firebase, &FirebaseManager::cloudError, this, &AccountDialog::onCloudError);

    openMode(currentPresetName, initialTab, focusSaveField);
}

void AccountDialog::openMode(const QString& currentPresetName, int initialTab, bool focusSaveField) {
    if (!currentPresetName.isEmpty()) {
        m_presetNameEdit->setText(currentPresetName);
    }

    loadLocalPresets();
    rebuildPresetsList();
    updateCloudControlsState();

    if (m_firebase->isLoggedIn()) {
        m_userEmailLabel->setText("Пользователь: " + m_firebase->userEmail());
        m_accountStack->setCurrentIndex(1);
        setStatus(m_presetsStatusLabel, "Загрузка облачных пресетов...");
        m_firebase->fetchPresets();
    } else {
        m_accountStack->setCurrentIndex(0);
    }

    m_mainTabs->setCurrentIndex(initialTab);

    if (focusSaveField && initialTab == 0) {
        m_presetNameEdit->setFocus();
        m_presetNameEdit->selectAll();
    } else {
        m_presetsList->setFocus();
    }
}

bool AccountDialog::eventFilter(QObject* obj, QEvent* event) {
    if (obj == m_presetsList && (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease)) {
        QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
        int key = keyEvent->key();

        // Навигация по списку остаётся у QListWidget
        if (key == Qt::Key_Up || key == Qt::Key_Down ||
            key == Qt::Key_Return || key == Qt::Key_Enter ||
            key == Qt::Key_Escape || key == Qt::Key_Delete) {
            return QDialog::eventFilter(obj, event);
        }

        // Остальные клавиши пробрасываем в синтезатор
        if (!keyEvent->isAutoRepeat()) {
            if (event->type() == QEvent::KeyPress) {
                emit forwardKeyPress(keyEvent->nativeScanCode());
            } else {
                emit forwardKeyRelease(keyEvent->nativeScanCode());
            }
        }
        return true;
    }
    return QDialog::eventFilter(obj, event);
}

void AccountDialog::keyPressEvent(QKeyEvent* event) {
    if (qobject_cast<QLineEdit*>(QApplication::focusWidget()) || event->key() == Qt::Key_Escape) {
        QDialog::keyPressEvent(event);
        return;
    }

    if (!event->isAutoRepeat()) {
        emit forwardKeyPress(event->nativeScanCode());
    }
    event->accept();
}

void AccountDialog::keyReleaseEvent(QKeyEvent* event) {
    if (qobject_cast<QLineEdit*>(QApplication::focusWidget()) || event->key() == Qt::Key_Escape) {
        QDialog::keyReleaseEvent(event);
        return;
    }

    if (!event->isAutoRepeat()) {
        emit forwardKeyRelease(event->nativeScanCode());
    }
    event->accept();
}

QIcon AccountDialog::createCloudIcon(bool synced) const {
    const int size = 24;
    QPixmap pix(size, size);
    pix.fill(Qt::transparent);

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);

    QPainterPath cloud;
    cloud.addRoundedRect(QRectF(4, 11, 16, 7), 3.5, 3.5);
    cloud.addEllipse(QRectF(6, 7, 8, 8));
    cloud.addEllipse(QRectF(11, 5, 7, 7));
    cloud = cloud.simplified();

    if (synced) {
        QRadialGradient glow(QPointF(12, 12), 11);
        glow.setColorAt(0.0, QColor(0, 210, 255, 160));
        glow.setColorAt(0.65, QColor(0, 170, 255, 70));
        glow.setColorAt(1.0, QColor(0, 170, 255, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(glow);
        p.drawEllipse(QRectF(1, 1, 22, 22));

        p.setBrush(QColor(0, 195, 255));
        p.setPen(QPen(QColor(0, 120, 200), 1.2));
        p.drawPath(cloud);
    } else {
        p.setBrush(QColor(160, 160, 165));
        p.setPen(QPen(QColor(110, 110, 115), 1.2));
        p.drawPath(cloud);

        p.setPen(QPen(QColor(200, 50, 50), 2.0, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(4, 4), QPointF(20, 20));
    }

    return QIcon(pix);
}

void AccountDialog::setupUI() {
    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    m_mainTabs = new QTabWidget(this);
    rootLayout->addWidget(m_mainTabs);

    // =====================================================
    // Вкладка 0: Пресеты (ПК и Облако)
    // =====================================================
    QWidget* presetsTab = new QWidget(this);
    QVBoxLayout* presetsTabLayout = new QVBoxLayout(presetsTab);

    QGroupBox* saveGroup = new QGroupBox("Сохранить текущий пресет", presetsTab);
    QHBoxLayout* saveRow = new QHBoxLayout(saveGroup);
    m_presetNameEdit = new QLineEdit(saveGroup);
    m_presetNameEdit->setPlaceholderText("Введите название пресета...");
    m_saveButton = new QPushButton("Сохранить", saveGroup);
    saveRow->addWidget(m_presetNameEdit);
    saveRow->addWidget(m_saveButton);
    presetsTabLayout->addWidget(saveGroup);

    QGroupBox* listGroup = new QGroupBox("Список пресетов (двойной клик — загрузить)", presetsTab);
    QVBoxLayout* listLayout = new QVBoxLayout(listGroup);

    m_presetsList = new QListWidget(listGroup);
    m_presetsList->setIconSize(QSize(20, 20));
    m_presetsList->installEventFilter(this);
    listLayout->addWidget(m_presetsList);

    QHBoxLayout* actionsRow = new QHBoxLayout();
    m_loadButton = new QPushButton("Загрузить в синт", listGroup);
    m_deleteButton = new QPushButton("Удалить", listGroup);
    m_refreshButton = new QPushButton("Обновить", listGroup);
    actionsRow->addWidget(m_loadButton);
    actionsRow->addWidget(m_deleteButton);
    actionsRow->addWidget(m_refreshButton);
    listLayout->addLayout(actionsRow);

    m_syncButton = new QPushButton("Синхронизировать с облаком", listGroup);
    listLayout->addWidget(m_syncButton);

    presetsTabLayout->addWidget(listGroup, 1);

    m_presetsStatusLabel = new QLabel("", presetsTab);
    m_presetsStatusLabel->setWordWrap(true);
    presetsTabLayout->addWidget(m_presetsStatusLabel);

    connect(m_saveButton, &QPushButton::clicked, this, &AccountDialog::onSavePresetClicked);
    connect(m_presetNameEdit, &QLineEdit::returnPressed, this, &AccountDialog::onSavePresetClicked);
    connect(m_loadButton, &QPushButton::clicked, this, &AccountDialog::onLoadPresetClicked);
    connect(m_presetsList, &QListWidget::itemDoubleClicked, this, &AccountDialog::onLoadPresetClicked);
    connect(m_deleteButton, &QPushButton::clicked, this, &AccountDialog::onDeletePresetClicked);
    connect(m_refreshButton, &QPushButton::clicked, this, &AccountDialog::onRefreshPresetsClicked);
    connect(m_syncButton, &QPushButton::clicked, this, &AccountDialog::onSyncClicked);

    m_mainTabs->addTab(presetsTab, "Пресеты");

    // =====================================================
    // Вкладка 1: Аккаунт (Вход / Регистрация / Профиль)
    // =====================================================
    QWidget* accountTab = new QWidget(this);
    QVBoxLayout* accountTabLayout = new QVBoxLayout(accountTab);
    m_accountStack = new QStackedWidget(accountTab);
    accountTabLayout->addWidget(m_accountStack);

    // --- Страница 0: Вход / Регистрация ---
    QWidget* authPage = new QWidget(accountTab);
    QVBoxLayout* authLayout = new QVBoxLayout(authPage);
    authLayout->setContentsMargins(0, 0, 0, 0);

    m_authTabs = new QTabWidget(authPage);

    // Вход
    QWidget* loginTab = new QWidget(authPage);
    QVBoxLayout* loginLayout = new QVBoxLayout(loginTab);
    QFormLayout* loginForm = new QFormLayout();
    m_loginEmailEdit = new QLineEdit(loginTab);
    m_loginEmailEdit->setPlaceholderText("example@mail.com");
    m_loginPassEdit = new QLineEdit(loginTab);
    m_loginPassEdit->setEchoMode(QLineEdit::Password);
    m_loginPassEdit->setPlaceholderText("Введите пароль");
    loginForm->addRow("Email:", m_loginEmailEdit);
    loginForm->addRow("Пароль:", m_loginPassEdit);
    loginLayout->addLayout(loginForm);

    m_loginShowPass = new QCheckBox("Показать пароль", loginTab);
    connect(m_loginShowPass, &QCheckBox::toggled, this, [this](bool checked) {
        m_loginPassEdit->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
    });
    loginLayout->addWidget(m_loginShowPass);

    m_loginButton = new QPushButton("Войти", loginTab);
    connect(m_loginButton, &QPushButton::clicked, this, &AccountDialog::onLoginClicked);
    connect(m_loginPassEdit, &QLineEdit::returnPressed, this, &AccountDialog::onLoginClicked);
    loginLayout->addWidget(m_loginButton);
    loginLayout->addStretch();
    m_authTabs->addTab(loginTab, "Вход");

    // Регистрация
    QWidget* regTab = new QWidget(authPage);
    QVBoxLayout* regLayout = new QVBoxLayout(regTab);
    QFormLayout* regForm = new QFormLayout();
    m_regEmailEdit = new QLineEdit(regTab);
    m_regEmailEdit->setPlaceholderText("example@mail.com");
    m_regPassEdit = new QLineEdit(regTab);
    m_regPassEdit->setEchoMode(QLineEdit::Password);
    m_regPassEdit->setPlaceholderText("Минимум 6 символов");
    m_regConfirmEdit = new QLineEdit(regTab);
    m_regConfirmEdit->setEchoMode(QLineEdit::Password);
    m_regConfirmEdit->setPlaceholderText("Повторите пароль");
    regForm->addRow("Email:", m_regEmailEdit);
    regForm->addRow("Пароль:", m_regPassEdit);
    regForm->addRow("Повтор:", m_regConfirmEdit);
    regLayout->addLayout(regForm);

    m_regShowPass = new QCheckBox("Показать пароль", regTab);
    connect(m_regShowPass, &QCheckBox::toggled, this, [this](bool checked) {
        QLineEdit::EchoMode mode = checked ? QLineEdit::Normal : QLineEdit::Password;
        m_regPassEdit->setEchoMode(mode);
        m_regConfirmEdit->setEchoMode(mode);
    });
    regLayout->addWidget(m_regShowPass);

    m_registerButton = new QPushButton("Создать аккаунт", regTab);
    connect(m_registerButton, &QPushButton::clicked, this, &AccountDialog::onRegisterClicked);
    connect(m_regConfirmEdit, &QLineEdit::returnPressed, this, &AccountDialog::onRegisterClicked);
    regLayout->addWidget(m_registerButton);
    regLayout->addStretch();
    m_authTabs->addTab(regTab, "Регистрация");

    authLayout->addWidget(m_authTabs);

    m_authStatusLabel = new QLabel("", authPage);
    m_authStatusLabel->setWordWrap(true);
    authLayout->addWidget(m_authStatusLabel);
    m_accountStack->addWidget(authPage);

    // --- Страница 1: Профиль ---
    QWidget* profilePage = new QWidget(accountTab);
    QVBoxLayout* profileLayout = new QVBoxLayout(profilePage);
    profileLayout->setContentsMargins(0, 0, 0, 0);

    QGroupBox* profileGroup = new QGroupBox("Профиль", profilePage);
    QVBoxLayout* profileGroupLayout = new QVBoxLayout(profileGroup);

    m_userEmailLabel = new QLabel("", profileGroup);
    profileGroupLayout->addWidget(m_userEmailLabel);

    QHBoxLayout* profileBtnRow = new QHBoxLayout();
    m_logoutButton = new QPushButton("Выйти", profileGroup);
    m_deleteAccountButton = new QPushButton("Удалить аккаунт", profileGroup);
    m_deleteAccountButton->setStyleSheet("color: #b00020;");
    profileBtnRow->addWidget(m_logoutButton);
    profileBtnRow->addStretch();
    profileBtnRow->addWidget(m_deleteAccountButton);
    profileGroupLayout->addLayout(profileBtnRow);

    profileLayout->addWidget(profileGroup);

    m_profileStatusLabel = new QLabel("", profilePage);
    m_profileStatusLabel->setWordWrap(true);
    profileLayout->addWidget(m_profileStatusLabel);
    profileLayout->addStretch();

    connect(m_logoutButton, &QPushButton::clicked, this, &AccountDialog::onLogoutClicked);
    connect(m_deleteAccountButton, &QPushButton::clicked, this, &AccountDialog::onDeleteAccountClicked);
    m_accountStack->addWidget(profilePage);

    m_mainTabs->addTab(accountTab, "Аккаунт");
}

void AccountDialog::setBusy(bool busy) {
    m_loginButton->setEnabled(!busy);
    m_registerButton->setEnabled(!busy);
    m_logoutButton->setEnabled(!busy);
    m_deleteAccountButton->setEnabled(!busy);
    m_saveButton->setEnabled(!busy);
    m_loadButton->setEnabled(!busy);
    m_deleteButton->setEnabled(!busy);
    m_refreshButton->setEnabled(!busy);
    m_syncButton->setEnabled(!busy && m_firebase->isLoggedIn());
}

void AccountDialog::setStatus(QLabel* label, const QString& text, bool isError) {
    label->setStyleSheet(isError ? "color: #b00020;" : "color: gray; font-style: italic;");
    label->setText(text);
}

void AccountDialog::updateCloudControlsState() {
    bool loggedIn = m_firebase->isLoggedIn();
    m_syncButton->setEnabled(loggedIn);
    m_syncButton->setToolTip(loggedIn ? "Синхронизировать локальные и облачные пресеты"
                                      : "Войдите в аккаунт для синхронизации с облаком");
}

void AccountDialog::loadLocalPresets() {
    m_localPresets.clear();
    QDir dir(m_localPresetsDir);
    if (!dir.exists()) {
        dir.mkpath(".");
        return;
    }

    QStringList files = dir.entryList({"*.synth"}, QDir::Files);
    for (const QString& fileName : files) {
        QFile file(dir.filePath(fileName));
        if (file.open(QIODevice::ReadOnly)) {
            QByteArray raw = file.readAll();
            file.close();
            if (!raw.isEmpty()) {
                QString baseName = QFileInfo(fileName).completeBaseName();
                m_localPresets.insert(baseName, raw);
            }
        }
    }
}

void AccountDialog::rebuildPresetsList() {
    m_presetsList->clear();

    QSet<QString> allNames;
    for (auto it = m_localPresets.begin(); it != m_localPresets.end(); ++it) {
        allNames.insert(it.key());
    }
    for (auto it = m_cloudPresets.begin(); it != m_cloudPresets.end(); ++it) {
        allNames.insert(it.key());
    }

    QStringList sortedNames = allNames.values();
    sortedNames.sort(Qt::CaseInsensitive);

    bool cloudConnected = m_firebase->isLoggedIn();

    for (const QString& name : sortedNames) {
        bool inLocal = m_localPresets.contains(name);
        bool inCloud = cloudConnected && m_cloudPresets.contains(name);

        QIcon icon = inCloud ? m_cloudSyncedIcon : m_cloudOfflineIcon;
        QListWidgetItem* item = new QListWidgetItem(icon, name, m_presetsList);
        item->setData(Qt::UserRole, name);

        if (inLocal && inCloud) {
            item->setToolTip("Синхронизировано (ПК и Облако)");
        } else if (inCloud) {
            item->setToolTip("В облаке (нажмите «Синхронизировать», чтобы скачать на ПК)");
        } else if (cloudConnected) {
            item->setToolTip("Только на ПК (не синхронизировано с облаком)");
        } else {
            item->setToolTip("Только на ПК (облако не подключено)");
        }
    }

    setStatus(m_presetsStatusLabel, QString("Найдено пресетов: %1").arg(sortedNames.size()));
}

void AccountDialog::notifyLocalPresetSaved(const QString& presetName) {
    loadLocalPresets();
    rebuildPresetsList();
    if (!m_firebase->isLoggedIn()) {
        setBusy(false);
        setStatus(m_presetsStatusLabel, "Сохранено локально: " + presetName);
    }
}

void AccountDialog::onLoginClicked() {
    QString email = m_loginEmailEdit->text().trimmed();
    QString pass = m_loginPassEdit->text();
    if (email.isEmpty() || pass.isEmpty()) {
        setStatus(m_authStatusLabel, "Введите email и пароль.", true);
        return;
    }
    setBusy(true);
    setStatus(m_authStatusLabel, "Выполняется вход...");
    m_firebase->signIn(email, pass);
}

void AccountDialog::onRegisterClicked() {
    QString email = m_regEmailEdit->text().trimmed();
    QString pass = m_regPassEdit->text();
    QString confirm = m_regConfirmEdit->text();

    if (email.isEmpty()) {
        setStatus(m_authStatusLabel, "Введите email.", true);
        return;
    }
    if (pass.length() < 6) {
        setStatus(m_authStatusLabel, "Пароль должен содержать минимум 6 символов.", true);
        return;
    }
    if (pass != confirm) {
        setStatus(m_authStatusLabel, "Пароли не совпадают.", true);
        return;
    }

    setBusy(true);
    setStatus(m_authStatusLabel, "Регистрация аккаунта...");
    m_firebase->signUp(email, pass);
}

void AccountDialog::onLogoutClicked() {
    m_firebase->signOut();
}

void AccountDialog::onDeleteAccountClicked() {
    auto reply = QMessageBox::warning(
        this,
        "Удаление аккаунта",
        "Вы уверены, что хотите навсегда удалить аккаунт и все облачные пресеты?\n"
        "Локальные пресеты на ПК останутся нетронутыми.",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
        );

    if (reply != QMessageBox::Yes) {
        return;
    }

    setBusy(true);
    setStatus(m_profileStatusLabel, "Удаление аккаунта...");
    m_firebase->deleteAccount();
}

void AccountDialog::onAuthSuccess(const QString& email) {
    QSettings settings("PrimalSynth", "SynthDemo");
    settings.setValue("account/lastEmail", email);

    setBusy(false);
    m_authStatusLabel->clear();
    m_profileStatusLabel->clear();
    m_loginPassEdit->clear();
    m_regPassEdit->clear();
    m_regConfirmEdit->clear();

    m_userEmailLabel->setText("Пользователь: " + email);
    m_accountStack->setCurrentIndex(1);
    updateCloudControlsState();

    m_mainTabs->setCurrentIndex(0);
    setStatus(m_presetsStatusLabel, "Вход выполнен. Загрузка облачных пресетов...");
    m_firebase->fetchPresets();
}

void AccountDialog::onAuthError(const QString& errorMessage) {
    setBusy(false);
    if (m_accountStack->currentIndex() == 1) {
        setStatus(m_profileStatusLabel, errorMessage, true);
    } else {
        setStatus(m_authStatusLabel, errorMessage, true);
    }
}

void AccountDialog::onSignedOut() {
    setBusy(false);
    m_cloudPresets.clear();
    m_accountStack->setCurrentIndex(0);
    updateCloudControlsState();
    rebuildPresetsList();
    if (m_authStatusLabel->text().isEmpty()) {
        setStatus(m_authStatusLabel, "Вы вышли из аккаунта.");
    }
}

void AccountDialog::onAccountDeleted() {
    QSettings settings("PrimalSynth", "SynthDemo");
    settings.remove("account/lastEmail");
    m_loginEmailEdit->clear();
    setStatus(m_authStatusLabel, "Аккаунт успешно удалён.");
}

void AccountDialog::onRefreshPresetsClicked() {
    loadLocalPresets();
    if (m_firebase->isLoggedIn()) {
        setBusy(true);
        setStatus(m_presetsStatusLabel, "Обновление списка...");
        m_firebase->fetchPresets();
    } else {
        rebuildPresetsList();
    }
}

void AccountDialog::onSavePresetClicked() {
    QString name = m_presetNameEdit->text().trimmed();
    if (name.isEmpty()) {
        setStatus(m_presetsStatusLabel, "Введите название пресета.", true);
        return;
    }
    if (m_firebase->isLoggedIn()) {
        setBusy(true);
        setStatus(m_presetsStatusLabel, "Сохранение локально и в облако...");
    } else {
        setStatus(m_presetsStatusLabel, "Сохранение...");
    }
    emit requestSaveCurrentPreset(name);
    m_presetsList->setFocus();
}

void AccountDialog::onLoadPresetClicked() {
    QListWidgetItem* item = m_presetsList->currentItem();
    if (!item) {
        setStatus(m_presetsStatusLabel, "Выберите пресет из списка.", true);
        return;
    }
    QString name = item->data(Qt::UserRole).toString();
    QByteArray rawData;
    if (m_localPresets.contains(name)) {
        rawData = m_localPresets.value(name);
    } else if (m_cloudPresets.contains(name)) {
        rawData = m_cloudPresets.value(name);
    }

    if (!rawData.isEmpty()) {
        m_presetNameEdit->setText(name);
        emit requestLoadPresetData(name, rawData);
        setStatus(m_presetsStatusLabel, "Пресет загружен: " + name);
        m_presetsList->setFocus();
    }
}

void AccountDialog::onDeletePresetClicked() {
    QListWidgetItem* item = m_presetsList->currentItem();
    if (!item) {
        setStatus(m_presetsStatusLabel, "Выберите пресет для удаления.", true);
        return;
    }
    QString name = item->data(Qt::UserRole).toString();

    QDir dir(m_localPresetsDir);
    QString localPath = dir.filePath(name + ".synth");
    if (QFile::exists(localPath)) {
        QFile::remove(localPath);
    }
    loadLocalPresets();

    if (m_firebase->isLoggedIn() && m_cloudPresets.contains(name)) {
        setBusy(true);
        setStatus(m_presetsStatusLabel, "Удаление...");
        m_firebase->deletePreset(name);
    } else {
        rebuildPresetsList();
        setStatus(m_presetsStatusLabel, "Удалено: " + name);
    }
}

void AccountDialog::onSyncClicked() {
    if (!m_firebase->isLoggedIn()) {
        setStatus(m_presetsStatusLabel, "Войдите в аккаунт во вкладке «Аккаунт».", true);
        return;
    }

    QDir dir(m_localPresetsDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    int downloaded = 0;
    int uploaded = 0;

    for (auto it = m_cloudPresets.begin(); it != m_cloudPresets.end(); ++it) {
        QString filePath = dir.filePath(it.key() + ".synth");
        if (!QFile::exists(filePath)) {
            QFile file(filePath);
            if (file.open(QIODevice::WriteOnly)) {
                file.write(it.value());
                file.close();
                downloaded++;
            }
        }
    }

    loadLocalPresets();
    m_pendingSyncUploads = 0;

    for (auto it = m_localPresets.begin(); it != m_localPresets.end(); ++it) {
        if (!m_cloudPresets.contains(it.key())) {
            m_pendingSyncUploads++;
            uploaded++;
            m_firebase->savePreset(it.key(), it.value());
        }
    }

    if (m_pendingSyncUploads > 0) {
        setBusy(true);
        setStatus(m_presetsStatusLabel,
                  QString("Синхронизация: скачано %1, отправляется %2...").arg(downloaded).arg(uploaded));
    } else if (downloaded > 0) {
        rebuildPresetsList();
        setStatus(m_presetsStatusLabel,
                  QString("Синхронизация завершена: скачано %1 пресет(ов).").arg(downloaded));
    } else {
        setStatus(m_presetsStatusLabel, "Всё уже синхронизировано.");
    }
}

void AccountDialog::onPresetsLoaded(const QMap<QString, QByteArray>& presets) {
    setBusy(false);
    m_cloudPresets = presets;
    loadLocalPresets();
    rebuildPresetsList();
}

void AccountDialog::onPresetSaved(const QString& presetName) {
    if (m_pendingSyncUploads > 0) {
        m_pendingSyncUploads--;
        if (m_pendingSyncUploads == 0) {
            setStatus(m_presetsStatusLabel, "Синхронизация завершена!");
            m_firebase->fetchPresets();
        }
        return;
    }

    setBusy(false);
    setStatus(m_presetsStatusLabel, "Сохранено (ПК + Облако): " + presetName);
    m_firebase->fetchPresets();
}

void AccountDialog::onPresetDeleted(const QString& presetName) {
    setBusy(false);
    setStatus(m_presetsStatusLabel, "Удалено: " + presetName);
    m_firebase->fetchPresets();
}

void AccountDialog::onCloudError(const QString& errorMessage) {
    m_pendingSyncUploads = 0;
    setBusy(false);
    setStatus(m_presetsStatusLabel, "Ошибка облака: " + errorMessage, true);
}

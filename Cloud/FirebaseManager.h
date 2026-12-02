#ifndef FIREBASEMANAGER_H
#define FIREBASEMANAGER_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QString>
#include <QByteArray>
#include <QMap>

class FirebaseManager : public QObject {
    Q_OBJECT

public:
    explicit FirebaseManager(QObject* parent = nullptr);

    void signUp(const QString& email, const QString& password);
    void signIn(const QString& email, const QString& password);
    void signOut();
    void deleteAccount();

    bool isLoggedIn() const { return !m_idToken.isEmpty() && !m_uid.isEmpty(); }
    QString userEmail() const { return m_email; }
    QString userId() const { return m_uid; }

    void savePreset(const QString& presetName, const QByteArray& rawData);
    void fetchPresets();
    void deletePreset(const QString& presetName);

signals:
    void authSuccess(const QString& email);
    void authError(const QString& errorMessage);
    void signedOut();
    void accountDeleted();

    void presetSaved(const QString& presetName);
    void presetDeleted(const QString& presetName);
    void presetsLoaded(const QMap<QString, QByteArray>& presets);
    void cloudError(const QString& errorMessage);

private:
    void sendAuthRequest(const QString& endpoint, const QString& email, const QString& password);
    void sendDeleteAuthAccount();
    QString sanitizeKey(const QString& name) const;
    QString parseFirebaseError(const QByteArray& responseData, const QString& fallback) const;
    QString translateErrorCode(const QString& code) const;

    QNetworkAccessManager* m_network;

    QString m_apiKey;
    QString m_dbUrl;

    QString m_idToken;
    QString m_uid;
    QString m_email;
};

#endif // FIREBASEMANAGER_H

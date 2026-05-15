#pragma once

#include <QObject>
#include <QPixmap>
#include <QVector>

#include <functional>

#include <domain/document_change_object.h>
#include <domain/document_object.h>
#include <domain/starcloud_api.h>

class QNetworkAccessManager;
class QNetworkReply;

namespace ManagementLayer {

class CloudServiceManager : public QObject
{
    Q_OBJECT

public:
    explicit CloudServiceManager(QObject* _parent = nullptr);
    ~CloudServiceManager() override;

    QVector<Domain::DocumentObjectType> blockedDocumentTypes() const;

public slots:
    void start();
    void askConfirmationCode(const QString& _email);
    void checkConfirmationCode(const QString& _email, const QString& _code);
    void askAccountInfo();
    void setAccountInfo(const QString& _email, const QString& _name, const QString& _description,
                        const QString& _subscriptionLanguage, bool _subscribed,
                        const QByteArray& _avatar);
    void activatePaymentOption(const Domain::PaymentOption& _paymentOption);
    void activatePaymentOptionAsGift(const Domain::PaymentOption& _paymentOption,
                                     const QString& _email, const QString& _greeting);
    void activatePromocode(const QString& _promocode);
    void terminateSession(const QString& _sessionKey);
    void logout();
    void askAvatar(const QString& _email);

    void askNotifications();
    void askTeams();
    void createTeam(const QString& _name, const QString& _description, const QByteArray& _avatar);
    void updateTeam(int _teamId, const QString& _name, const QString& _description,
                    const QByteArray& _avatar);
    void removeTeam(int _teamId);
    void exitFormTeam(int _teamId);
    void addTeamMember(int _teamId, const QString& _email, const QString& _nameForTeam, int _role);
    void updateTeamMember(int _teamId, const QString& _email, const QString& _nameForTeam,
                          int _role, bool _hasAccessToAllProjects,
                          bool _allowGrantAccessToProjects);
    void removeTeamMember(int _teamId, const QString& _email);

    void askProjects();
    void createProject(const QString& _name, int _teamId);
    void updateProject(int _id, const QString& _name, const QString& _logline,
                       const QByteArray& _cover);
    void removeProject(int _id);
    void unsubscribeFromProject(int _id);
    void addProjectCollaborator(int _projectId, const QString& _email, int _role,
                                const QHash<QUuid, int>& _permissions);
    void updateProjectCollaborator(int _projectId, const QString& _email, int _role,
                                   const QHash<QUuid, int>& _permissions);
    void removeProjectCollaborator(int _projectId, const QString& _email);

    void openStructure(int _projectId);
    void openProjectInfo(int _projectId);
    void openScreenplayDictionaries(int _projectId);
    void openDocument(int _projectId, Domain::DocumentObject* _document,
                      const QByteArray& _draftSource = {});
    void openDocuments(int _projectId, const QVector<Domain::DocumentObject*>& _documents);
    void closeProject(int _projectId);
    void closeDocument(int _projectId, const QUuid& _documentUuid);
    void startDocumentChange(int _projectId, const QUuid& _documentUuid);
    void pushDocumentChange(int _projectId, const QUuid& _documentUuid,
                            const QVector<Domain::DocumentChangeObject*>& _changes);
    void pushDocumentChange(int _projectId, const QUuid& _documentUuid, const QByteArray& _content);
    void removeDocument(int _projectId, const QUuid& _documentUuid);
    void updateCursor(int _projectId, const QUuid& _documentUuid, const QByteArray& _cursorData);
    void sendDocumentToReview(int _projectId, const QUuid& _documentUuid, const QString& _draftName,
                              const QString& _comment);

    void askSessionStatistics(const QDateTime& _from);
    void pushSessionStatistics(const QVector<Domain::SessionStatistics>& _sessionStatistics);

    void aiRephraseText(const QString& _sourceText, const QString& _style);
    void aiExpandText(const QString& _sourceText);
    void aiShortenText(const QString& _sourceText);
    void aiInsertText(const QString& _after, const QString& _before);
    void aiSummarizeText(const QString& _sourceText);
    void aiTranslateText(const QString& _text, const QString& _languageCode);
    void aiTranslateDocument(const QVector<QString>& _text, const QString& _languageCode,
                             Domain::DocumentObjectType _type);
    void aiGenerateSynopsis(const QVector<QString>& _scenes, int _maxWordsPerScene,
                            int _wordsRequired);
    void aiGenerateNovel(const QVector<QString>& _scenes, int _wordsRequired);
    void aiGenerateScript(const QVector<QString>& _chapters, int _wordsRequired);
    void aiGenerateText(const QString& _promptPrefix, const QString& _prompt,
                        const QString& _promptSuffix);
    void aiGenerateImage(const QString& _promptPrefix, const QString& _prompt,
                         const QString& _promptSuffix);

signals:
    void connected();
    void disconnected();
    void notificationsReceived(const QVector<Domain::Notification>& _notifications);
    void appVersionUpgradeRequired();
    void confirmationCodeInfoRecieved(int _codeLength);
    void loginCompleted(bool _isNewAccount);
    void accountInfoReceived(const Domain::AccountInfo& _accountInfo);
    void giftSent(const QString& _message);
    void promocodeActivated(const QString& _message);
    void promocodeErrorRecieved(const QString& _error);
    void logoutRequired();
    void avatarRecieved(const QString& _email, const QByteArray& _avatar);
    void teamsReceived(const QVector<Domain::TeamInfo>& _teams);
    void teamCreated(const Domain::TeamInfo& _team);
    void teamUpdated(const Domain::TeamInfo& _team);
    void teamRemoved(int _id);
    void projectsReceived(const QVector<Domain::ProjectInfo>& _projects);
    void projectCreated(const Domain::ProjectInfo& _project);
    void projectUpdated(const Domain::ProjectInfo& _project);
    void projectRemoved(int _projectId);
    void projectCantBeSynced();
    void documentReceived(const Domain::DocumentInfo& _documentInfo);
    void documentChanged(const Domain::DocumentInfo& _documentInfo);
    void documentChangeAllowed(const QUuid& _documentUuid);
    void documentChangesPushed(const QUuid& _documentUuid);
    void cursorsChanged(int _projectId, const QVector<Domain::CursorInfo>& _cursors);
    void sessionStatisticsReceived(const QVector<Domain::SessionStatistics>& _sessionStatistics,
                                   bool _ableToShowDeatils);
    void buyCreditsRequested();
    void textRephrased(const QString& _text);
    void textExpanded(const QString& _text);
    void textShortened(const QString& _text);
    void textInserted(const QString& _text);
    void textSummarizeed(const QString& _text);
    void textTranslated(const QString& _text);
    void documentTranslated(const QVector<QString>& _text);
    void synopsisGenerated(const QString& _text);
    void novelGenerated(const QString& _text);
    void scriptGenerated(const QString& _text);
    void textGenerated(const QString& _text);
    void imageGenerated(const QPixmap& _image);

private:
    void generateText(const QString& _prompt, const QObject* _context,
                      const std::function<void(const QString&)>& _onSuccess);
    void generateOllama(const QString& _prompt, const QObject* _context,
                        const std::function<void(const QString&)>& _onSuccess);
    void generateOpenAiCompatible(const QString& _prompt, const QObject* _context,
                                  const std::function<void(const QString&)>& _onSuccess);
    QString fallbackText(const QString& _prompt) const;
    QString localModel() const;
    QString backend() const;
    QString endpoint() const;

    QNetworkAccessManager* m_network = nullptr;
};

} // namespace ManagementLayer

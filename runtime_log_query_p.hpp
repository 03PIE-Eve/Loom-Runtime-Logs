/** @file runtime_log_query_p.hpp
 * @brief 日志快照、独立回读、续读与导出使用同一值契约。
 */
#pragma once
#include "desktop_log_query.hpp"

namespace plugin_runtime::ui::detail
{
inline constexpr int maxLogPageSize = 1000;

struct LogUpdate {
    std::vector<LogRecord> rows;
    LogPosition resume;
    LogSourceCatalog sources;
    std::vector<LogLossRange> missing, expired;
    std::optional<LogPersistence> persistence;
    QString warning;
    bool more = false;
    bool missingIncomplete = false;
};

class LogQuery final : public DesktopLogQuery {
public:
    /** 在线查询借用归档，调用者须保证归档存活。离线查询持有工作区路径和可选的用户数据目录。 */
    explicit LogQuery(const DesktopArchive& archive) : archive_(&archive) {}
    explicit LogQuery(QString workspace, QString dataRoot = {})
        : workspace_(std::move(workspace)), dataRoot_(std::move(dataRoot)) {}
    /** 固定当前运行的事件上界，后续分页和导出共享同一快照。 */
    LogCursor begin(const QString& run, const LogFilter& filter = {}, quint64 before = 0) const override;
    std::vector<LogRun> runs() const;
    /** 已解码的来源和扫描告警可同时返回；调用者据此区分完整目录和部分目录。 */
    LogSourceResult sources(const QString& run) const;
    LogQueryPage page(const LogCursor& cursor, int limit = defaultLogPageSize) const override;
    LogLookup locate(const QString& run, quint64 eventId) const override;
    LogUpdate replay(const LogPosition& after, const LogFilter& filter = {}, int limit = defaultLogPageSize) const;
    bool exportText(const LogCursor& cursor, QIODevice& output, QString& error) const override;

private:
    QString scan(const QString& run, quint64 before, const std::function<bool(const LogRecord&)>& visitor) const;
    quint64 acceptedThrough(const QString& run) const;
    std::vector<LogLossRange> expirations(const QString& run, quint64 after, quint64 through) const;
    const DesktopArchive* archive_ = nullptr;
    QString workspace_, dataRoot_;
};

// 在订阅者的调度器上从上次游标续读。取消后没有需要释放的回调或宿主引用。
class LogSubscription {
public:
    explicit LogSubscription(LogPosition checkpoint, LogFilter filter = {})
        : checkpoint_(std::move(checkpoint)), filter_(std::move(filter)) {}
    std::optional<LogUpdate> poll(const LogQuery& query, int limit = defaultLogPageSize);
    LogPosition checkpoint() const { return checkpoint_; }
    void cancel() { cancelled_ = true; }
private:
    LogPosition checkpoint_;
    LogFilter filter_;
    bool cancelled_ = false;
};
} // namespace plugin_runtime::ui::detail

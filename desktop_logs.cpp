#include "desktop_run_log.hpp"
#include "runtime_log_archive_p.hpp"

namespace plugin_runtime::workbench {
namespace {
class RunSink final : public DesktopRunLogOwner {
public:
    explicit RunSink(std::shared_ptr<ui::detail::RuntimeLogArchive> archive) : archive_(std::move(archive)) {}
    Result<std::uint64_t> write(std::string text, ui::OutputLevel level, ui::OutputDiagnostic diagnostic) override
    { return archive_->writePlatform(std::move(text), level, std::move(diagnostic)); }
    void finish(bool clean) override { archive_->finish(clean); }
private:
    std::shared_ptr<ui::detail::RuntimeLogArchive> archive_;
};
}

Task<void> activateDesktopLogs(Context context)
{
    auto bootstrap = context.consume<DesktopLogBootstrap>({desktopLogBootstrapKey});
    if (!bootstrap.hasValue()) return failedTask(bootstrap.error());
    DesktopLogBootstrap data;
    auto read = bootstrap.value().withService([&](const DesktopLogBootstrap& value) { data = value; });
    if (!read.hasValue()) return failedTask(read.error());
    auto run = std::make_shared<ui::detail::RuntimeLogArchive>(data.workspace, data.version);
    auto archive = context.provide({desktopLogServiceKey}, std::make_shared<ui::detail::DesktopArchiveHandle>(run));
    if (!archive.hasValue()) return failedTask(archive.error());
    auto sink = std::make_shared<RunSink>(std::move(run));
    auto output = context.provide<DesktopRunLogSink>({desktopRunLogSinkKey}, sink);
    if (!output.hasValue()) return failedTask(output.error());
    auto owner = context.provide({desktopLogOwnerKey}, std::make_shared<DesktopRunLogOwnerHandle>(std::move(sink)));
    return owner.hasValue() ? completedTask() : failedTask(owner.error());
}
}

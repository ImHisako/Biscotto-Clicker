#include "pch.h"
#include "common/Logger.h"

#include "common/Helpers.h"

#include <ShlObj.h>

Logger& Logger::Get()
{
    static Logger logger;
    return logger;
}

Logger::Logger()
{
    wchar_t documents[MAX_PATH]{};
    std::filesystem::path directory;
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, SHGFP_TYPE_CURRENT, documents)))
        directory = documents;

    file_.open(directory / "BiscottoClicker.log");
    file_ << biscotto::get_date_str("%Y %d %b") << '\n';
}

void Logger::Write(LogType type, std::string_view message)
{
    std::lock_guard lock(mutex_);
    const char* prefix = type == LogType::Error ? "[!] " : "[.] ";
    std::cout << prefix << message << std::endl;
    file_ << prefix << message << std::endl;
}

#pragma once

#include "OriginIndex.hpp"

#include <atomic>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace ModOrigins
{
/// Owns the index. Builds it on a background thread, so that the game doesn't start any slower.
class Runtime
{
public:
    static Runtime& Get();

    void Start();
    void Stop();

    bool IsReady() const { return m_ready.load(std::memory_order_acquire); }

    /// Index, or null if it isn't ready yet or could not be built.
    const OriginIndex* Index() const { return IsReady() && m_valid ? m_index.get() : nullptr; }

    /// Messages collected while building.
    const std::vector<std::string>& Messages() const { return m_messages; }

    const std::filesystem::path& PluginDir() const { return m_pluginDir; }

private:
    void Build();

    std::thread m_worker;
    std::atomic<bool> m_ready{false};
    bool m_valid{false};
    std::unique_ptr<OriginIndex> m_index;
    std::vector<std::string> m_messages;
    std::filesystem::path m_pluginDir;
};
}

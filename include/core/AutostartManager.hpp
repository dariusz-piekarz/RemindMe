#pragma once

class AutostartManager final
{
public:
    [[nodiscard]]
    bool isEnabled() const;

    bool setEnabled(bool enabled);
    void ensureEnabledOnFirstRun();
};

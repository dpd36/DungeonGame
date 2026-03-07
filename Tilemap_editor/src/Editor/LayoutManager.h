#pragma once
#include <string>
#include <vector>
#include <filesystem>

class LayoutManager
{
public:
    LayoutManager();

    void initialize();

    std::vector<std::string> listLayouts() const;
    bool layoutExists(const std::string& name) const;

    std::string getCurrentLayout() const;

    void saveLayoutAs(const std::string& name, bool overwrite = false);
    void loadLayout(const std::string& name);
    void loadDefaultLayout();

    void renameLayout(const std::string& oldName, const std::string& newName);
    void deleteLayout(const std::string& name);

private:
    std::filesystem::path rootDir;
    std::filesystem::path layoutsDir;
    std::string currentLayout;
};





#include "FileOpener.hpp"
//Importing
optional<fs::path> getDBFilePath() {
    char const* filterPatterns[1] = { "*.db" };
    char const* filePathStr = tinyfd_openFileDialog("Choose a file to open", "", 1, filterPatterns, "DB files", 0);

    //Check if the user selected a file or cancelled
    if (filePathStr == nullptr) {
        return nullopt;
    }

    //Convert the C-style string to a filesystem path
    fs::path selectedPath(filePathStr);
    return selectedPath;
}
optional<fs::path> getDBCFilePath() {
    char const* filterPatterns[1] = { "*.dbc" };
    char const* filePathStr = tinyfd_openFileDialog("Choose a file to open", "", 1, filterPatterns, "DBC files", 0);

    //Check if the user selected a file or cancelled
    if (filePathStr == nullptr) {
        return nullopt;
    }

    //Convert the C-style string to a filesystem path
    fs::path selectedPath(filePathStr);
    return selectedPath;
}
//exporitng
optional<fs::path> getDBExportPath() {
    char const* filterPatterns[1] = { "*.db" };
    char const* filePathStr = tinyfd_saveFileDialog("Export DB file", "export.db", 1, filterPatterns, "DB files");

    //Check if the user cancelled
    if (filePathStr == nullptr) {
        return nullopt;
    }

    //Convert the C-style string to a filesystem path
    fs::path selectedPath(filePathStr);
    return selectedPath;
}
optional<fs::path> getDBCExportPath() {
    char const* filterPatterns[1] = { "*.dbc" };
    char const* filePathStr = tinyfd_saveFileDialog("Export DBC file", "export.dbc", 1, filterPatterns, "DBC files");

    //Check if the user canclled
    if (filePathStr == nullptr) {
        return nullopt;
    }

    //Convert the C-style string to a filesystem path
    fs::path selectedPath(filePathStr);
    return selectedPath;
}
//validating filepath
bool selectedDBPathVaild(std::optional<fs::path> path, Error& e) {
    if (!path.has_value()) {
        e.setMessage("The Selected Path Is Invalid");
        e.setID("FO");
        e.setCode(101);
        return 1;
    }
    else if (path->extension() != ".db") {
        e.setMessage("The File Chosen Is The Wrong Type");
        e.setID("FO");
        e.setCode(102);
        return 1;
    }
    e.setMessage(path->filename().string() + "Was Chosen");
    e.setID("FO");
    e.setCode(0);
    return 0;
}
bool selectedDBCPathValid(optional<fs::path> path, Error& e) {
    if (!path.has_value()) {
        e.setMessage("The Selected Path Is Invalid");
        e.setID("FO");
        e.setCode(103);
        return 1;
    }

    if (path->extension() != ".dbc") {
        e.setMessage("The File Chosen Is The Wrong Type");
        e.setID("FO");
        e.setCode(104);
        return 1;
    }
    e.setMessage(path->filename().string() + "Was Chosen");
    e.setID("FO");
    e.setCode(0);
    return 0;
}
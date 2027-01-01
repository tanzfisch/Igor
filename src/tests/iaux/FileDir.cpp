#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/system/iaFile.h>
#include <iaux/system/iaPath.h>
using namespace iaux;

IAUX_TEST(FileDirTests, Initial)
{
    iaPath dir("");
    IAUX_EXPECT_EQUAL(dir.getAbsolutePath().isEmpty(), true);
}

#ifdef IGOR_LINUX
IAUX_TEST(FileDirTests, FixPathLinux)
{
    IAUX_EXPECT_EQUAL(iaPath::fixPath(L"/foo/bar"), "/foo/bar");
    IAUX_EXPECT_EQUAL(iaPath::fixPath(L"/foo/blue/../bar"), "/foo/bar");
    IAUX_EXPECT_EQUAL(iaPath::fixPath(L"/foo/blue/../bar.txt"), "/foo/bar.txt");
}
#endif

#ifdef IGOR_WINDOWS
IAUX_TEST(FileDirTests, FixPathWindows)
{
    IAUX_EXPECT_EQUAL(iaPath::fixPath(L"c:\\foo\\bar"), "c:\\foo\\bar");
    IAUX_EXPECT_EQUAL(iaPath::fixPath(L"c:\\foo\\blue\\..\\bar"), "c:\\foo\\bar");
    IAUX_EXPECT_EQUAL(iaPath::fixPath(L"c:\\foo\\blue\\..\\bar.txt"), "c:\\foo\\bar.txt");
}
#endif
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace
{
    struct TempDirGuard
    {
        std::filesystem::path root;

        TempDirGuard(const char *name)
            : root(std::filesystem::temp_directory_path() / name)
        {
            std::error_code ec;
            std::filesystem::remove_all(root, ec);
            std::filesystem::create_directories(root, ec);
        }

        ~TempDirGuard()
        {
            std::error_code ec;
            std::filesystem::remove_all(root, ec);
        }
    };
}

IAUX_TEST(FileDirTests, PathDecompositionAndOperators)
{
    iaPath empty;
    IAUX_EXPECT_TRUE(empty.getAbsolutePath().isEmpty());

    iaPath p(L"/foo/bar/baz.txt");
    IAUX_EXPECT_EQUAL(p.getName(), L"baz.txt");
    IAUX_EXPECT_EQUAL(p.getStem(), L""); // getStem returns empty for non-existent path
    IAUX_EXPECT_EQUAL(p.getExtension(), L"txt");
    IAUX_EXPECT_EQUAL(p.getParentPath(), L"/foo/bar");

    IAUX_EXPECT_EQUAL(iaPath::getName(L"/a/b/file.cpp"), L"file.cpp");
    IAUX_EXPECT_EQUAL(iaPath::getStem(L"/a/b/file.cpp"), L"");
    IAUX_EXPECT_EQUAL(iaPath::getExtension(L"/a/b/file.cpp"), L"cpp");
    IAUX_EXPECT_EQUAL(iaPath::getParentPath(L"/a/b/file.cpp"), L"/a/b");

    // Assignment and comparison
    iaPath q;
    q = L"/foo/bar/baz.txt";
    IAUX_EXPECT_TRUE(q == L"/foo/bar/baz.txt");
    IAUX_EXPECT_FALSE(q != L"/foo/bar/baz.txt");
    IAUX_EXPECT_TRUE(q != L"/other");

    IAUX_EXPECT_TRUE(iaPath::directoryIsAbsolute(L"/foo/bar"));
    IAUX_EXPECT_FALSE(iaPath::directoryIsAbsolute(L"relative/path"));

    IAUX_EXPECT_FALSE(p.isRoot());
    IAUX_EXPECT_FALSE(empty.isRoot());
#ifdef IGOR_LINUX
    iaPath root("/");
    IAUX_EXPECT_TRUE(root.isRoot());
#endif

    IAUX_EXPECT_FALSE(iaPath::getCurrentDirectory().isEmpty());
    IAUX_EXPECT_EQUAL(iaPath::getRelativePath(L"/a/b", L"/a/b/c/d.txt"), L"c/d.txt");

    std::wstringstream ss;
    ss << p;
    IAUX_EXPECT_FALSE(ss.str().empty());
}

IAUX_TEST(FileDirTests, PathDirectoryOperationsAndFileIO)
{
    TempDirGuard guard("iaux_test_filedir");
    const iaString rootStr(guard.root.string().c_str());
    const iaString subDir = rootStr + L"/sub";
    const iaString filePath = rootStr + L"/hello.dat";
    const iaString copyPath = rootStr + L"/hello_copy.dat";
    const iaString renamedPath = rootStr + L"/hello_renamed.dat";

    IAUX_EXPECT_TRUE(iaPath::exists(rootStr));
    IAUX_EXPECT_TRUE(iaPath::isDirectory(rootStr));
    IAUX_EXPECT_FALSE(iaPath::isFile(rootStr));
    IAUX_EXPECT_TRUE(iaPath::isEmpty(rootStr));

    iaPath::makeDirectory(subDir);
    IAUX_EXPECT_TRUE(iaPath::exists(subDir));
    IAUX_EXPECT_TRUE(iaPath::isDirectory(subDir));
    IAUX_EXPECT_FALSE(iaPath::isEmpty(rootStr));

    // Write binary file via iaFile
    {
        iaFile file(filePath);
        IAUX_EXPECT_FALSE(file.isOpen());
        IAUX_EXPECT_TRUE(file.open(iaFileOpenMode::WriteBinary));
        IAUX_EXPECT_TRUE(file.isOpen());
        IAUX_EXPECT_TRUE(file.getFileOpenMode() == iaFileOpenMode::WriteBinary);
        IAUX_EXPECT_EQUAL(file.getName(), L"hello.dat");
        IAUX_EXPECT_EQUAL(file.getStem(), L"hello");
        IAUX_EXPECT_EQUAL(file.getExtension(), L"dat");
        IAUX_EXPECT_EQUAL(file.getParentPath(), rootStr);
        IAUX_EXPECT_EQUAL(file.getFullFileName(), filePath);

        IAUX_EXPECT_TRUE(file.write(10, "IgorEngine"));
        IAUX_EXPECT_EQUAL(file.getSize(), 10);
        file.close();
        IAUX_EXPECT_FALSE(file.isOpen());
    }

    IAUX_EXPECT_TRUE(iaPath::exists(filePath));
    IAUX_EXPECT_TRUE(iaPath::isFile(filePath));
    IAUX_EXPECT_EQUAL(iaPath::getStem(filePath), L"hello");
    IAUX_EXPECT_EQUAL(iaPath(filePath).getStem(), L"hello");
    IAUX_EXPECT_FALSE(iaPath::isSymlink(filePath));

    // Read binary file back (full and with offset)
    {
        iaFile file(filePath);
        IAUX_EXPECT_TRUE(file.open(iaFileOpenMode::ReadBinary));
        IAUX_EXPECT_EQUAL(file.getSize(), 10);

        char buf[11] = {0};
        IAUX_EXPECT_TRUE(file.read(10, buf));
        IAUX_EXPECT_EQUAL(std::memcmp(buf, "IgorEngine", 10), 0);

        char tail[7] = {0};
        IAUX_EXPECT_TRUE(file.read(6, tail, 4));
        IAUX_EXPECT_EQUAL(std::memcmp(tail, "Engine", 6), 0);
        IAUX_EXPECT_EQUAL(file.getLastModifiedTime(), iaPath::getLastModifiedTime(filePath));
        file.close();
    }

    // ReadWriteBinary open/setSize/close
    {
        iaFile file(filePath);
        IAUX_EXPECT_TRUE(file.open(iaFileOpenMode::ReadWriteBinary));
        IAUX_EXPECT_TRUE(file.isOpen());
        IAUX_EXPECT_TRUE(file.getFileOpenMode() == iaFileOpenMode::ReadWriteBinary);
        IAUX_EXPECT_TRUE(file.setSize(4));
        IAUX_EXPECT_EQUAL(file.getSize(), 4);
        file.close();
    }

    // Nonexistent file open for read fails
    {
        iaFile missing(rootStr + L"/does_not_exist.bin");
        IAUX_EXPECT_FALSE(missing.open(iaFileOpenMode::ReadBinary));
        IAUX_EXPECT_FALSE(missing.isOpen());
    }

    // Copy, rename, remove, getDirectories, getFiles, generateUniqueFilename
    iaPath::copy(filePath, copyPath);
    IAUX_EXPECT_TRUE(iaPath::exists(copyPath));

    iaPath::rename(copyPath, renamedPath);
    IAUX_EXPECT_FALSE(iaPath::exists(copyPath));
    IAUX_EXPECT_TRUE(iaPath::exists(renamedPath));

    iaPath rootPath(rootStr);
    auto dirs = rootPath.getDirectories(false, true);
    IAUX_EXPECT_EQUAL(dirs.size(), static_cast<size_t>(1));

    auto files = rootPath.getFiles(L"*.dat", false, true);
    IAUX_EXPECT_EQUAL(files.size(), static_cast<size_t>(2));

    iaString unique = iaPath::generateUniqueFilename(filePath);
    IAUX_EXPECT_NOT_EQUAL(unique, filePath);
    IAUX_EXPECT_EQUAL(unique, rootStr + L"/hello1.dat");

    iaPath::remove(renamedPath);
    IAUX_EXPECT_FALSE(iaPath::exists(renamedPath));

    // iaFileOpenMode toString & stream
    IAUX_EXPECT_FALSE(toString(iaFileOpenMode::ReadBinary).isEmpty());
    IAUX_EXPECT_FALSE(toString(iaFileOpenMode::WriteBinary).isEmpty());
    IAUX_EXPECT_FALSE(toString(iaFileOpenMode::ReadWriteBinary).isEmpty());
    std::wstringstream ssMode;
    ssMode << iaFileOpenMode::ReadBinary;
    IAUX_EXPECT_FALSE(ssMode.str().empty());
}

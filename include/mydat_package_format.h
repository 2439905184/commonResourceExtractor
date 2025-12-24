#ifndef PACKAGE_FORMAT_H
#define PACKAGE_FORMAT_H

#include <cstdint>
#include <string>
#include <vector>
#include <filesystem>

namespace PackageFormat {

#pragma pack(push, 1)
struct PackageHeader {
    char magic[4] = {'P', 'A', 'C', 'K'};  // 魔数
    uint32_t version = 0x0100;             // 版本 1.0
    uint64_t total_size = 0;               // 总大小
    uint32_t file_count = 0;               // 文件数量
    uint64_t index_offset = 0;             // 索引偏移
    uint64_t data_offset = 0;              // 数据偏移
    char reserved[32] = {0};               // 保留
    
    static constexpr uint32_t CURRENT_VERSION = 0x0100;
    // 使用静态函数获取大小
    static constexpr uint32_t SIZE() { return sizeof(PackageHeader); }
};

struct IndexEntry {
    char file_name[256] = {0};             // 文件名
    uint64_t offset = 0;                   // 数据偏移
    uint64_t size = 0;                     // 文件大小
    uint64_t original_size = 0;            // 原始大小
    uint32_t checksum = 0;                 // 校验和
    uint8_t flags = 0;                     // 标志位
    char reserved[7] = {0};                // 保留
    
    // 使用静态函数获取大小
    static constexpr uint32_t SIZE() { return sizeof(IndexEntry); }
};
#pragma pack(pop)

// 定义常量别名（可选的）
constexpr uint32_t HEADER_SIZE = PackageHeader::SIZE();
constexpr uint32_t ENTRY_SIZE = IndexEntry::SIZE();

// 文件信息结构
struct FileInfo {
    std::string relative_path;  // 相对路径
    uint64_t size;              // 文件大小
    uint32_t checksum;          // 校验和
};

// 打包器类
class Packager {
public:
    Packager();
    ~Packager();
    
    // 创建新的封包文件
    bool createPackage(const std::string& package_path);
    
    // 添加文件到封包
    bool addFile(const std::string& file_path, const std::string& relative_path = "");
    
    // 添加整个目录到封包
    bool addDirectory(const std::string& dir_path);
    
    // 完成打包并关闭
    bool finalize();
    
    // 获取错误信息
    std::string getLastError() const;
    
private:
    struct InternalFileInfo {
        std::string relative_path;
        std::string full_path;
        uint64_t size;
        uint32_t checksum;
        uint64_t offset;
    };
    
    std::string package_path_;
    std::FILE* package_file_ = nullptr;
    std::vector<InternalFileInfo> files_;
    std::string last_error_;
    PackageHeader header_;
    
    bool writeHeader();
    bool writeIndexTable();
    bool writeFileData();
    uint32_t calculateChecksum(const std::string& file_path);
};

// 解包器类
class Extractor {
public:
    Extractor();
    ~Extractor();
    
    // 打开封包文件
    bool openPackage(const std::string& package_path);
    
    // 列出封包内容
    std::vector<std::string> listFiles();
    
    // 提取单个文件
    bool extractFile(const std::string& file_name, const std::string& output_path);
    
    // 提取所有文件到目录
    bool extractAll(const std::string& output_dir);
    
    // 获取文件信息
    FileInfo getFileInfo(const std::string& file_name);
    
    // 关闭封包
    void close();
    
    // 获取错误信息
    std::string getLastError() const;
    
private:
    struct InternalIndexEntry : public IndexEntry {
        std::string file_name_str;  // 方便使用的字符串
    };
    
    std::string package_path_;
    std::FILE* package_file_ = nullptr;
    PackageHeader header_;
    std::vector<InternalIndexEntry> index_entries_;
    std::string last_error_;
    
    bool readHeader();
    bool readIndexTable();
    bool validateHeader(const PackageHeader& header);
    bool validateIndexEntry(const IndexEntry& entry);
};

} // namespace PackageFormat

#endif // PACKAGE_FORMAT_H
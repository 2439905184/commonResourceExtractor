#include "include/mydat_package_format.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <algorithm>
#include <functional>
#include <filesystem>

namespace PackageFormat {

// ============ Packager 实现 ============

Packager::Packager() = default;

Packager::~Packager() {
    if (package_file_) {
        std::fclose(package_file_);
    }
}

bool Packager::createPackage(const std::string& package_path) {
    if (package_file_) {
        last_error_ = "Package already created";
        return false;
    }
    
    package_path_ = package_path;
    package_file_ = std::fopen(package_path.c_str(), "wb");
    if (!package_file_) {
        last_error_ = "Failed to create package file: " + package_path;
        return false;
    }
    
    // 写入临时文件头（后面会更新）
    header_ = PackageHeader();
    if (std::fwrite(&header_, PackageHeader::SIZE(), 1, package_file_) != 1) {
        last_error_ = "Failed to write header";
        return false;
    }
    
    files_.clear();
    return true;
}

bool Packager::addFile(const std::string& file_path, const std::string& relative_path) {
    if (!package_file_) {
        last_error_ = "Package not created";
        return false;
    }
    
    namespace fs = std::filesystem;
    
    try {
        // 检查文件是否存在
        if (!fs::exists(file_path)) {
            last_error_ = "File does not exist: " + file_path;
            return false;
        }
        
        // 获取文件大小
        auto file_size = fs::file_size(file_path);
        if (file_size == 0) {
            std::cerr << "Warning: File is empty: " << file_path << std::endl;
        }
        
        // 生成相对路径
        std::string rel_path = relative_path.empty() 
            ? fs::path(file_path).filename().string() 
            : relative_path;
        
        // 添加到文件列表
        InternalFileInfo file_info;
        file_info.full_path = file_path;
        file_info.relative_path = rel_path;
        file_info.size = file_size;
        file_info.checksum = calculateChecksum(file_path);
        
        files_.push_back(file_info);
        
        std::cout << "Added file: " << rel_path 
                  << " (" << file_size << " bytes)" << std::endl;
        
        return true;
    } catch (const std::exception& e) {
        last_error_ = std::string("Error adding file: ") + e.what();
        return false;
    }
}

bool Packager::addDirectory(const std::string& dir_path) {
    namespace fs = std::filesystem;
    
    try {
        if (!fs::exists(dir_path) || !fs::is_directory(dir_path)) {
            last_error_ = "Directory does not exist: " + dir_path;
            return false;
        }
        
        // 使用绝对路径
        fs::path base_path = fs::absolute(dir_path);
        std::string base_path_str = base_path.string();
        size_t base_path_len = base_path_str.length();
        
        // 确保路径以分隔符结尾
        if (base_path_str.back() != fs::path::preferred_separator) {
            base_path_str += fs::path::preferred_separator;
            base_path_len++;
        }
        
        std::cout << "Base directory: " << base_path_str << std::endl;
        std::cout << "Base path length: " << base_path_len << std::endl;
        
        // 递归遍历目录
        size_t file_count = 0;
        for (const auto& entry : fs::recursive_directory_iterator(dir_path)) {
            if (entry.is_regular_file()) {
                try {
                    std::string full_path = entry.path().string();
                    
                    // 确保路径是绝对的
                    fs::path abs_path = fs::absolute(entry.path());
                    std::string abs_path_str = abs_path.string();
                    
                    // 计算相对路径
                    std::string rel_path;
                    if (abs_path_str.find(base_path_str) == 0) {
                        // 文件在基目录内
                        rel_path = abs_path_str.substr(base_path_len);
                    } else {
                        // 文件不在基目录内，只使用文件名
                        rel_path = entry.path().filename().string();
                    }
                    
                    // 替换路径分隔符为 /
                    std::replace(rel_path.begin(), rel_path.end(), '\\', '/');
                    
                    std::cout << "Found file: " << full_path << std::endl;
                    std::cout << "Relative path: " << rel_path << std::endl;
                    
                    if (!addFile(abs_path_str, rel_path)) {
                        return false;
                    }
                    
                    file_count++;
                } catch (const std::exception& e) {
                    std::cerr << "Warning: Error processing file " 
                              << entry.path().string() << ": " << e.what() << std::endl;
                    continue;
                }
            }
        }
        
        if (file_count == 0) {
            std::cout << "Warning: No files found in directory: " << dir_path << std::endl;
        } else {
            std::cout << "Found " << file_count << " files in directory." << std::endl;
        }
        
        return true;
    } catch (const std::exception& e) {
        last_error_ = std::string("Error adding directory: ") + e.what();
        return false;
    }
}

bool Packager::writeHeader() {
    if (!package_file_) {
        last_error_ = "Package file not opened";
        return false;
    }
    
    // 回写更新后的文件头
    std::fseek(package_file_, 0, SEEK_SET);
    if (std::fwrite(&header_, PackageHeader::SIZE(), 1, package_file_) != 1) {
        last_error_ = "Failed to update header";
        return false;
    }
    
    return true;
}

bool Packager::writeIndexTable() {
    if (!package_file_) {
        last_error_ = "Package file not opened";
        return false;
    }
    
    // 定位到索引表位置
    std::fseek(package_file_, static_cast<long>(header_.index_offset), SEEK_SET);
    
    uint64_t current_data_offset = header_.data_offset;
    
    for (auto& file_info : files_) {
        IndexEntry entry;
        std::memset(&entry, 0, IndexEntry::SIZE());
        
        // 设置文件名（确保不会溢出）
        size_t name_len = std::min(file_info.relative_path.length(), sizeof(entry.file_name) - 1);
        std::strncpy(entry.file_name, file_info.relative_path.c_str(), name_len);
        entry.file_name[name_len] = '\0';  // 确保以null结尾
        
        // 设置其他字段
        entry.offset = current_data_offset;
        entry.size = file_info.size;
        entry.original_size = file_info.size;
        entry.checksum = file_info.checksum;
        entry.flags = 0;  // 未压缩
        
        file_info.offset = current_data_offset;
        current_data_offset += file_info.size;
        
        // 写入索引条目
        if (std::fwrite(&entry, IndexEntry::SIZE(), 1, package_file_) != 1) {
            last_error_ = "Failed to write index entry";
            return false;
        }
    }
    
    return true;
}

bool Packager::writeFileData() {
    if (!package_file_) {
        last_error_ = "Package file not opened";
        return false;
    }
    
    for (const auto& file_info : files_) {
        std::ifstream input_file(file_info.full_path, std::ios::binary);
        if (!input_file) {
            last_error_ = "Failed to open source file: " + file_info.full_path;
            return false;
        }
        
        // 移动到数据位置
        std::fseek(package_file_, static_cast<long>(file_info.offset), SEEK_SET);
        
        // 复制文件数据
        const size_t buffer_size = 8192;
        char buffer[buffer_size];
        
        uint64_t remaining = file_info.size;
        while (remaining > 0) {
            size_t to_read = static_cast<size_t>(std::min<uint64_t>(remaining, buffer_size));
            input_file.read(buffer, to_read);
            
            if (input_file.gcount() != static_cast<std::streamsize>(to_read)) {
                last_error_ = "Failed to read source file: " + file_info.full_path;
                return false;
            }
            
            if (std::fwrite(buffer, 1, to_read, package_file_) != to_read) {
                last_error_ = "Failed to write file data";
                return false;
            }
            
            remaining -= to_read;
        }
        
        std::cout << "Wrote file data: " << file_info.relative_path 
                  << " (" << file_info.size << " bytes)" << std::endl;
    }
    
    return true;
}

bool Packager::finalize() {
    if (!package_file_) {
        last_error_ = "Package not created";
        return false;
    }
    
    // 1. 计算偏移量
    header_.index_offset = PackageHeader::SIZE();
    header_.data_offset = header_.index_offset + files_.size() * IndexEntry::SIZE();
    header_.file_count = static_cast<uint32_t>(files_.size());
    
    // 2. 写入索引表
    if (!writeIndexTable()) {
        return false;
    }
    
    // 3. 写入文件数据
    if (!writeFileData()) {
        return false;
    }
    
    // 4. 更新文件头中的总大小
    std::fseek(package_file_, 0, SEEK_END);
    long file_size = std::ftell(package_file_);
    if (file_size == -1) {
        last_error_ = "Failed to get file size";
        return false;
    }
    header_.total_size = static_cast<uint64_t>(file_size);
    
    // 5. 更新文件头
    if (!writeHeader()) {
        return false;
    }
    
    // 6. 关闭文件
    std::fclose(package_file_);
    package_file_ = nullptr;
    
    std::cout << "\nPackage created successfully: " << package_path_ << std::endl;
    std::cout << "Total files: " << files_.size() << std::endl;
    std::cout << "Package size: " << header_.total_size << " bytes" << std::endl;
    
    return true;
}

uint32_t Packager::calculateChecksum(const std::string& file_path) {
    // 简单的校验和计算（也可以使用CRC32）
    std::ifstream file(file_path, std::ios::binary);
    if (!file) {
        return 0;
    }
    
    uint32_t checksum = 0;
    char buffer[1024];
    
    while (file.read(buffer, sizeof(buffer))) {
        for (size_t i = 0; i < file.gcount(); ++i) {
            checksum += static_cast<uint8_t>(buffer[i]);
        }
    }
    
    // 处理最后一块
    for (std::streamsize i = 0; i < file.gcount(); ++i) {
        checksum += static_cast<uint8_t>(buffer[i]);
    }
    
    return checksum;
}

std::string Packager::getLastError() const {
    return last_error_;
}

// ============ Extractor 实现 ============

Extractor::Extractor() = default;

Extractor::~Extractor() {
    close();
}

bool Extractor::openPackage(const std::string& package_path) {
    if (package_file_) {
        close();
    }
    
    std::cout << "[DEBUG] Opening package: " << package_path << std::endl;
    
    package_path_ = package_path;
    package_file_ = std::fopen(package_path.c_str(), "rb");
    if (!package_file_) {
        last_error_ = "Failed to open package: " + package_path;
        std::cerr << "[ERROR] " << last_error_ << std::endl;
        return false;
    }
    
    std::cout << "[DEBUG] File opened successfully" << std::endl;
    
    // 读取文件头
    if (!readHeader()) {
        std::cerr << "[ERROR] Failed to read header: " << last_error_ << std::endl;
        return false;
    }
    
    std::cout << "[DEBUG] Header read successfully" << std::endl;
    
    // 验证文件头
    if (!validateHeader(header_)) {
        last_error_ = "Invalid package format";
        std::cerr << "[ERROR] " << last_error_ << std::endl;
        return false;
    }
    
    // 读取索引表
    if (!readIndexTable()) {
        std::cerr << "[ERROR] Failed to read index table: " << last_error_ << std::endl;
        return false;
    }
    
    std::cout << "Package opened: " << package_path << std::endl;
    std::cout << "Version: " << (header_.version >> 8) << "." 
              << (header_.version & 0xFF) << std::endl;
    std::cout << "Files count: " << header_.file_count << std::endl;
    
    return true;
}

bool Extractor::readHeader() {
    if (std::fread(&header_, PackageHeader::SIZE(), 1, package_file_) != 1) {
        last_error_ = "Failed to read package header";
        return false;
    }
    return true;
}

bool Extractor::validateHeader(const PackageHeader& header) {
    // 检查魔数
    if (std::strncmp(header.magic, "PACK", 4) != 0) {
        last_error_ = "Invalid magic number";
        return false;
    }
    
    // 检查版本（只支持1.x版本）
    if ((header.version >> 8) != 1) {
        last_error_ = "Unsupported package version";
        return false;
    }
    
    return true;
}

bool Extractor::validateIndexEntry(const IndexEntry& entry) {
    if (entry.offset == 0) {
        return false;
    }
    
    if (entry.size == 0) {
        // 空文件是允许的
        return true;
    }
    
    // 检查偏移量是否合理
    if (entry.offset < header_.data_offset) {
        return false;
    }
    
    return true;
}

bool Extractor::readIndexTable() {
    // 定位到索引表
    std::cout << "[DEBUG] Seeking to index offset: " << header_.index_offset << std::endl;
    
    if (std::fseek(package_file_, static_cast<long>(header_.index_offset), SEEK_SET) != 0) {
        last_error_ = "Failed to seek to index table";
        std::cerr << "[ERROR] " << last_error_ << std::endl;
        return false;
    }
    
    std::cout << "[DEBUG] Reading " << header_.file_count << " index entries" << std::endl;
    
    index_entries_.clear();
    index_entries_.reserve(header_.file_count);//作用：预分配内存空间 结果：分配足够的空间来存储 header_.file_count 个元素
    
    // 读取所有索引条目
    for (uint32_t i = 0; i < header_.file_count; ++i) {
        IndexEntry entry;
        if (std::fread(&entry, IndexEntry::SIZE(), 1, package_file_) != 1) {
            last_error_ = "Failed to read index entry " + std::to_string(i);
            std::cerr << "[ERROR] " << last_error_ << std::endl;
            return false;
        }
        
        // 验证索引条目
        if (!validateIndexEntry(entry)) {
            last_error_ = "Invalid index entry " + std::to_string(i);
            std::cerr << "[ERROR] " << last_error_ << std::endl;
            return false;
        }
        
        // 创建内部索引条目并手动复制字段
        InternalIndexEntry internal_entry;
        internal_entry.file_name_str = std::string(entry.file_name);
        internal_entry.offset = entry.offset;
        internal_entry.size = entry.size;
        internal_entry.original_size = entry.original_size;
        internal_entry.checksum = entry.checksum;
        internal_entry.flags = entry.flags;
        
        index_entries_.push_back(internal_entry);
        
        // 简单验证
        if (entry.offset < header_.data_offset || 
            entry.offset + entry.size > header_.total_size) {
            last_error_ = "Invalid file offset/size in index entry " + std::to_string(i);
            std::cerr << "[ERROR] " << last_error_ << std::endl;
            std::cerr << "[ERROR] offset=" << entry.offset 
                      << ", size=" << entry.size 
                      << ", data_offset=" << header_.data_offset 
                      << ", total_size=" << header_.total_size << std::endl;
            return false;
        }
        
        std::cout << "[DEBUG] Index entry " << i << ": " 
                  << internal_entry.file_name_str 
                  << " (size=" << internal_entry.size 
                  << ", offset=" << internal_entry.offset << ")" << std::endl;
    }
    
    std::cout << "[DEBUG] Index table read successfully" << std::endl;
    return true;
}

std::vector<std::string> Extractor::listFiles() {
    std::vector<std::string> file_list;
    for (const auto& entry : index_entries_) {
        file_list.push_back(entry.file_name_str);
    }
    return file_list;
}

bool Extractor::extractFile(const std::string& file_name, const std::string& output_path) {
    // 查找文件
    auto it = std::find_if(index_entries_.begin(), index_entries_.end(),
        [&](const InternalIndexEntry& entry) {
            return entry.file_name_str == file_name;
        });
    
    if (it == index_entries_.end()) {
        last_error_ = "File not found in package: " + file_name;
        return false;
    }
    
    const auto& entry = *it;
    
    // 创建输出目录
    namespace fs = std::filesystem;
    fs::path output_file_path = fs::path(output_path) / fs::path(file_name).filename();
    fs::create_directories(output_file_path.parent_path());
    
    // 打开输出文件
    std::ofstream output_file(output_file_path, std::ios::binary);
    if (!output_file) {
        last_error_ = "Failed to create output file: " + output_file_path.string();
        return false;
    }
    
    // 定位到文件数据
    if (std::fseek(package_file_, static_cast<long>(entry.offset), SEEK_SET) != 0) {
        last_error_ = "Failed to seek to file data";
        return false;
    }
    
    // 读取文件数据
    const size_t buffer_size = 8192;
    char buffer[buffer_size];
    uint64_t remaining = entry.size;
    
    while (remaining > 0) {
        size_t to_read = static_cast<size_t>(std::min<uint64_t>(remaining, buffer_size));
        
        if (std::fread(buffer, 1, to_read, package_file_) != to_read) {
            last_error_ = "Failed to read file data";
            return false;
        }
        
        output_file.write(buffer, to_read);
        if (!output_file) {
            last_error_ = "Failed to write output file";
            return false;
        }
        
        remaining -= to_read;
    }
    
    // 验证校验和（可选）
    output_file.close();
    
    uint32_t extracted_checksum = 0;
    std::ifstream verify_file(output_file_path, std::ios::binary);
    char verify_buffer[1024];
    
    while (verify_file.read(verify_buffer, sizeof(verify_buffer))) {
        for (size_t i = 0; i < verify_file.gcount(); ++i) {
            extracted_checksum += static_cast<uint8_t>(verify_buffer[i]);
        }
    }
    
    if (extracted_checksum != entry.checksum) {
        std::cerr << "Warning: Checksum mismatch for file: " << file_name << std::endl;
        std::cerr << "Expected: " << entry.checksum 
                  << ", Got: " << extracted_checksum << std::endl;
    }
    
    std::cout << "Extracted: " << file_name 
              << " (" << entry.size << " bytes)" << std::endl;
    
    return true;
}

bool Extractor::extractAll(const std::string& output_dir) {
    namespace fs = std::filesystem;
    
    std::cout << "[DEBUG] Extracting to: " << output_dir << std::endl;
    
    // 创建输出目录（确保存在）
    try {
        fs::create_directories(output_dir);
    } catch (const std::exception& e) {
        last_error_ = "Failed to create output directory: " + output_dir + " - " + e.what();
        std::cerr << "[ERROR] " << last_error_ << std::endl;
        return false;
    }
    
    std::cout << "[DEBUG] Output directory created/verified" << std::endl;
    
    // 提取所有文件
    for (const auto& entry : index_entries_) {
        // 创建完整的输出路径
        fs::path rel_path(entry.file_name_str);
        fs::path full_path = fs::path(output_dir) / rel_path;
        
        std::cout << "[DEBUG] Extracting: " << entry.file_name_str 
                  << " to " << full_path.string() << std::endl;
        
        // 创建父目录
        try {
            fs::create_directories(full_path.parent_path());
        } catch (const std::exception& e) {
            last_error_ = "Failed to create directory for: " + full_path.string() + " - " + e.what();
            std::cerr << "[ERROR] " << last_error_ << std::endl;
            return false;
        }
        
        // 定位到文件数据
        std::cout << "[DEBUG] Seeking to offset: " << entry.offset << std::endl;
        if (std::fseek(package_file_, static_cast<long>(entry.offset), SEEK_SET) != 0) {
            last_error_ = "Failed to seek to file data: " + entry.file_name_str;
            std::cerr << "[ERROR] " << last_error_ << std::endl;
            return false;
        }
        
        // 打开输出文件
        std::ofstream output_file(full_path, std::ios::binary);
        if (!output_file) {
            last_error_ = "Failed to create file: " + full_path.string();
            std::cerr << "[ERROR] " << last_error_ << std::endl;
            return false;
        }
        
        // 复制数据
        const size_t buffer_size = 8192;
        char buffer[buffer_size];
        uint64_t remaining = entry.size;
        size_t total_written = 0;
        
        while (remaining > 0) {
            size_t to_read = static_cast<size_t>(std::min<uint64_t>(remaining, buffer_size));
            
            size_t bytes_read = std::fread(buffer, 1, to_read, package_file_);
            if (bytes_read != to_read) {
                last_error_ = "Failed to read file data: expected " + 
                             std::to_string(to_read) + " bytes, got " + 
                             std::to_string(bytes_read);
                std::cerr << "[ERROR] " << last_error_ << std::endl;
                return false;
            }
            
            output_file.write(buffer, bytes_read);
            if (!output_file) {
                last_error_ = "Failed to write file data";
                std::cerr << "[ERROR] " << last_error_ << std::endl;
                return false;
            }
            
            remaining -= bytes_read;
            total_written += bytes_read;
        }
        
        std::cout << "[DEBUG] Successfully wrote " << total_written 
                  << " bytes to " << full_path.string() << std::endl;
        
        std::cout << "  " << entry.file_name_str 
                  << " (" << entry.size << " bytes)" << std::endl;
    }
    
    std::cout << "\nExtraction complete!" << std::endl;
    return true;
}

FileInfo Extractor::getFileInfo(const std::string& file_name) {
    auto it = std::find_if(index_entries_.begin(), index_entries_.end(),
        [&](const InternalIndexEntry& entry) {
            return entry.file_name_str == file_name;
        });
    
    if (it == index_entries_.end()) {
        return FileInfo{};
    }
    
    const auto& entry = *it;
    return FileInfo{entry.file_name_str, entry.size, entry.checksum};
}

void Extractor::close() {
    if (package_file_) {
        std::fclose(package_file_);
        package_file_ = nullptr;
    }
    
    index_entries_.clear();
    header_ = PackageHeader();
}

std::string Extractor::getLastError() const {
    return last_error_;
}

} // namespace PackageFormat
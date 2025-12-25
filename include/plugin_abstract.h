#include <string>
class Plugin 
{
public:
    virtual bool match(std::string& fileName) = 0;
    virtual int extract_file(std::string packageFile, std::string outputDir) = 0;
    virtual int extract_directory(std::string packageDir, std::string outputDir) = 0;
};
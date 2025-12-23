#ifndef PLUGIN_H
#define PLUGIN_H
#include <string>

#define plugin_ext_flag_pkg 1 //封包型
#define plugin_ext_flag_res 2 //资源型
#define plugin_ext_flag_dir 3 //含目录
#define plugin_ext_flag_recursion 4 //资源递归处理

struct plugin_infomation{
	const char *copyright;	/* 封包系统的版权描述信息 */
	const char *system;	/* 封包系统的描述信息 */
	const char *package;	/* 封包扩展名 */
	const char *revision;	/* 版本 */
	const char *author;	/* 作者 */
	const char *date;		/* 完成日期 */
	const char *notion;	/* 其他信息 */
};
struct plugin_ext_operation
{
	bool match(char *fileName);
	int extract_directory(char *directory);
	int extract_resource(char *fileName);
};
struct plugin_register_callback
{
	struct plugin *plugin;
	int add_extension(struct plugin,char *extension,struct plugin_ext_operation * operation,long flags);
};
//bool match(char *fileName);
bool match(std::string fileName);
bool search_plugins(std::string fileName);
#endif
// #define CUI_EPARA			1	/* 参数错误 */
// #define CUI_EOPEN			2	/* 初始化失败 */
// #define CUI_EREAD			3	/* 读操作失败 */
// #define CUI_EWRITE			4	/* 写操作失败 */
// #define CUI_ESEEK			5	/* 定位操作失败 */
// #define CUI_EREADVEC		6
// #define CUI_EWRITEVEC		7
// #define CUI_EMATCH			8	/* 不支持的封包文件 */
// #define CUI_EMEM			9	/* 内存分配失败 */
// #define CUI_EUNCOMPR		10	/* 解压缩失败 */
// #define CUI_ECOMPR			11	/* 压缩失败 */
// #define CUI_ELEN			12
// #define CUI_ECREATE			13
// #define CUI_ELOC			14
// #define CUI_EREADONLY		15
// #define CUI_EREADVECONLY	16
// #define CUI_EIMPACT			17	/* 发生错误,但继续提取 */
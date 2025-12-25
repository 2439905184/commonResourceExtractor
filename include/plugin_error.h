#ifndef PLUGIN_ERROR_H
#define PLUGIN_ERROR_H

#define PLUGIN_SUCCESS          0
#define PLUGIN_EPARA			1	/* 参数错误 */
#define PLUGIN_EOPEN			2	/* 初始化失败 */
#define PLUGIN_EREAD			3	/* 读操作失败 */
#define PLUGIN_EWRITE			4	/* 写操作失败 */
#define PLUGIN_ESEEK			5	/* 定位操作失败 */
#define PLUGIN_EREADVEC		    6
#define PLUGIN_EWRITEVEC		7
#define PLUGIN_EMATCH			8	/* 不支持的封包文件 */
#define PLUGIN_EMEM			9	/* 内存分配失败 */
#define PLUGIN_EUNCOMPR		10	/* 解压缩失败 */
#define PLUGIN_ECOMPR			11	/* 压缩失败 */
#define PLUGIN_ELEN			12
#define PLUGIN_ECREATE			13
#define PLUGIN_ELOC			14
#define PLUGIN_EREADONLY		15
#define PLUGIN_EREADVECONLY	16
#define PLUGIN_EIMPACT			17	/* 发生错误,但继续提取 */
	
#endif	/* PLUGIN_ERROR_H */
	
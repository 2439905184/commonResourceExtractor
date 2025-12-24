#include "include/plugin_common.h"
#include <fstream>
void plugin_common_release(struct package *pkg, struct package_directory *pkg_dir)
{
	/*if (pkg_dir->directory) {
		free(pkg_dir->directory);
		pkg_dir->directory = NULL;
	}
	pkg->pio->close(pkg);
    */
}
void plugin_common_release(std::ifstream fin)
{
    fin.close();
}
static int plugin_common_save_resource(struct resource *res, struct package_resource *pkg_res)
{
	/*
	if (res->rio->create(res))
		return -PLUGIN_ECREATE;

	if (pkg_res->actual_data && pkg_res->actual_data_length) {
		if (res->rio->write(res, pkg_res->actual_data, pkg_res->actual_data_length)) {
			res->rio->close(res);
			return -PLUGIN_EWRITE;
		}
	} else if (pkg_res->raw_data && pkg_res->raw_data_length) {
		if (res->rio->write(res, pkg_res->raw_data, pkg_res->raw_data_length)) {
			res->rio->close(res);
			return -PLUGIN_EWRITE;
		}
	}

	res->rio->close(res);*/
	
	return 0;
}
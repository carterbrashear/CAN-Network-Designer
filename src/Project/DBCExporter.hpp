#ifndef DBCEXPORTER_HPP
#define DBCEXPORTER_HPP
#include <string>
#include <cstdint>
#include "../Database/DatabaseManager.hpp"
#include "../Error/Error.hpp"

class DBCExporter {
public:
	static Error exportBus(DatabaseManager& db, int64_t bus_id, const std::string& filepath);
};
#endif
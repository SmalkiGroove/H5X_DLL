#pragma once

#include <algorithm>
#include <string.h>
#include <vector>

namespace events {
	// Name of the effect file whose registrations are running (Events.cpp)
	const char* registering_file();

	// Handlers sorted by order, then by file name: the same on every machine
	template <typename T> struct Handlers {
		struct Entry { int order; const char* file; T handler; };
		std::vector<Entry> list;

		void add(int order, T handler) {
			Entry entry = { order, registering_file(), handler };
			auto before = [](const Entry& a, const Entry& b) {
				return a.order != b.order ? a.order < b.order : strcmp(a.file, b.file) < 0;
			};
			list.insert(std::upper_bound(list.begin(), list.end(), entry, before), entry);
		}
	};
}

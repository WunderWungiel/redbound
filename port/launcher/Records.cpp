#include "Records.h"
#include "Paths.h"
#include <stdio.h>
#include <string>

namespace redbound {

static std::vector<int> defaultRecords() {
	std::vector<int> v;
	v.push_back(3500);
	v.push_back(2000);
	v.push_back(1000);
	return v;
}

static std::string recordsPath() { return userDataDir() + "/level2.scores"; }

std::vector<int> arcadeRecords() {
	std::vector<int> scores;
	if (FILE* f = fopen(recordsPath().c_str(), "r")) {
		int v;
		while (scores.size() < 3 && fscanf(f, "%d", &v) == 1) scores.push_back(v);
		fclose(f);
	}
	return scores.empty() ? defaultRecords() : scores;
}

bool arcadeRecordsAreDefault() { return arcadeRecords() == defaultRecords(); }

int recordArcadeScore(int meters, std::vector<int>& scores) {
	scores = arcadeRecords();
	int rank = -1;
	for (int i = 0; i < (int)scores.size(); ++i)
		if (meters > scores[i]) {
			rank = i;
			break;
		}
	if (rank < 0 && scores.size() < 3) rank = (int)scores.size();
	if (rank >= 0) {
		scores.insert(scores.begin() + rank, meters);
		if (scores.size() > 3) scores.resize(3);
	}
	makeDirectories(userDataDir());
	if (FILE* f = fopen(recordsPath().c_str(), "w")) {
		for (size_t i = 0; i < scores.size(); ++i) fprintf(f, "%d\n", scores[i]);
		fclose(f);
	}
	return rank;
}

void clearArcadeRecords() { remove(recordsPath().c_str()); }

}

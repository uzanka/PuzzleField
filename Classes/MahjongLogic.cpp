// SPDX-License-Identifier: GPL-3.0
#include "MahjongLogic.h"
#include <algorithm>

namespace puzzle {

namespace {
int Group(int face) { return face >= 38 ? 35 : face >= 34 ? 34 : face; }  // 花同士、季節同士は組になる
}

bool MahjongLogic::Load(const std::vector<std::string>& rows) {
  tiles.clear();
  for (int y = 0; y < static_cast<int>(rows.size()); y++)
    for (int x = 0; x < static_cast<int>(rows[y].size()); x++)
      if (rows[y][x] >= '1' && rows[y][x] <= '4')
        for (int z = 0; z < rows[y][x] - '0'; z++) tiles.push_back({x, y, z, 0, true});
  return !tiles.empty() && tiles.size() % 2 == 0 && tiles.size() <= 144;
}

void MahjongLogic::Deal(std::mt19937& random) {
  // 牌の組を用意する (34種 x 2組 + 花2組 + 季節2組 = 72組)
  std::vector<std::pair<int, int>> faces;
  for (int f = 0; f < 34; f++) { faces.push_back({f, f}); faces.push_back({f, f}); }
  faces.push_back({34, 35}); faces.push_back({36, 37});
  faces.push_back({38, 39}); faces.push_back({40, 41});
  std::shuffle(faces.begin(), faces.end(), random);

  // 空の牌を「取れる順」に2枚ずつ取り除き、その順に絵柄を割り当てる
  for (int attempt = 0; attempt < 1000; attempt++) {
    for (auto& t : tiles) t.present = true;
    solution.clear();
    while (Remaining() > 0) {
      std::vector<int> open;
      for (int i = 0; i < static_cast<int>(tiles.size()); i++)
        if (IsFree(i)) open.push_back(i);
      if (open.size() < 2) break;
      std::shuffle(open.begin(), open.end(), random);
      tiles[open[0]].present = tiles[open[1]].present = false;
      solution.push_back({open[0], open[1]});
    }
    if (Remaining() == 0) break;
  }
  for (size_t i = 0; i < solution.size(); i++) {
    tiles[solution[i].first].face = faces[i].first;
    tiles[solution[i].second].face = faces[i].second;
  }
  for (auto& t : tiles) t.present = true;
  history_.clear();
}

bool MahjongLogic::Exists(int x, int y, int z) const {
  for (const auto& t : tiles)
    if (t.present && t.x == x && t.y == y && t.z == z) return true;
  return false;
}

bool MahjongLogic::IsFree(int i) const {
  const Tile& t = tiles[i];
  return t.present && !Exists(t.x, t.y, t.z + 1) &&
         (!Exists(t.x - 1, t.y, t.z) || !Exists(t.x + 1, t.y, t.z));
}

bool MahjongLogic::CanPair(int a, int b) const {
  return a != b && IsFree(a) && IsFree(b) && Group(tiles[a].face) == Group(tiles[b].face);
}

bool MahjongLogic::Remove(int a, int b) {
  if (!CanPair(a, b)) return false;
  tiles[a].present = tiles[b].present = false;
  history_.push_back({a, b});
  return true;
}

bool MahjongLogic::Undo() {
  if (history_.empty()) return false;
  tiles[history_.back().first].present = tiles[history_.back().second].present = true;
  history_.pop_back();
  return true;
}

bool MahjongLogic::FindPair(int* a, int* b) const {
  const int n = static_cast<int>(tiles.size());
  for (int i = 0; i < n; i++)
    for (int j = i + 1; j < n; j++)
      if (CanPair(i, j)) { *a = i; *b = j; return true; }
  return false;
}

int MahjongLogic::Remaining() const {
  return static_cast<int>(std::count_if(tiles.begin(), tiles.end(), [](const Tile& t) { return t.present; }));
}

}  // puzzle

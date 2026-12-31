// SPDX-License-Identifier: GPL-3.0
// 麻雀牌合わせ (上海) のルール (描画に依存しない)
#pragma once
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace puzzle {

class MahjongLogic {
public:
  // face: 0-8 萬, 9-17 筒, 18-26 索, 27-33 字牌, 34-37 花, 38-41 季節
  struct Tile { int x, y, z, face; bool present; };

  // rows の '1'～'4' はその位置に積む段数
  bool Load(const std::vector<std::string>& rows);
  void Deal(std::mt19937& random);             // 必ず解ける並びで配る
  bool IsFree(int i) const;
  bool CanPair(int a, int b) const;
  bool Remove(int a, int b);
  bool Undo();
  bool FindPair(int* a, int* b) const;
  int Remaining() const;

  std::vector<Tile> tiles;
  std::vector<std::pair<int, int>> solution;   // 配ったときの正解手順

private:
  bool Exists(int x, int y, int z) const;
  std::vector<std::pair<int, int>> history_;
};

}  // puzzle

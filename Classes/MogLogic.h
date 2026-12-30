// SPDX-License-Identifier: GPL-3.0
// 「モグの青晶はこび」のルール (描画に依存しない)
#pragma once
#include <string>
#include <vector>

namespace puzzle {

class MogLogic {
public:
  enum Action { kNone, kLeft, kRight, kUp, kDown, kSleep };
  struct Stone { int x, y; bool blue; int fall; };            // fall: 0=静止, 1以上=落下中
  struct Foe { int x, y, dir; bool chaser; int sleep; bool alive; };

  void Load(const std::vector<std::string>& rows);
  void Step(Action action);                                   // 1ティック進める
  bool IsCleared() const;
  bool IsDead() const { return dead_; }
  int Width() const { return width_; }
  int Height() const { return static_cast<int>(rows_.size()); }
  char Terrain(int x, int y) const;                           // '#', 'H', 'G', 'K', ' '
  std::string Key() const;                                    // 状態の識別子 (テスト用)

  int px = 0, py = 0, items = 0;
  std::vector<Stone> stones;
  std::vector<Foe> foes;

private:
  int StoneAt(int x, int y) const;
  int FoeAt(int x, int y) const;                              // 生きている敵
  bool Open(int x, int y) const;                              // 壁も石もない
  bool Supported(int x, int y) const;                         // 人や敵が落ちない位置
  void Control(Action action);
  void DropStones();
  void MoveFoes();
  void Touch();

  std::vector<std::string> rows_;
  int width_ = 0, ticks_ = 0;
  bool dead_ = false;
};

}  // puzzle

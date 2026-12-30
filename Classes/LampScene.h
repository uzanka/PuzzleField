// SPDX-License-Identifier: GPL-3.0
#pragma once
#include "PuzzleFieldScene.h"
#include <string>
#include <vector>

namespace puzzle {

class LampScene : public PuzzleFieldScene {
public:
  static LampScene* create(const std::string& title, const std::string& filename, int index);

protected:
  bool StartPuzzle() override;
  void StopPuzzle() override { unschedule("tick"); }
  void ReplaceScene(const int) override {}
  void OnKeyPressedUp() override { Move(0, -1); }
  void OnKeyPressedDown() override { Move(0, 1); }
  void OnKeyPressedLeft() override { Move(-1, 0); }
  void OnKeyPressedRight() override { Move(1, 0); }
  void OnKeyPressedSpace() override;
  void OnKeyPressedEscape() override { StopPuzzle(); EscapePuzzle(); }
  std::string GetOperationDescription() override { return "移動>2468  灯を振る>Space  中断>Esc"; }

private:
  static const int N = 19;
  struct Foe { int x, y, type, hp; };          // 0:霧玉 1:灰吐き 2:霧の主
  struct Shot { int x, y, dx, dy; };
  void NewFloor();
  void Move(int dx, int dy);
  void Tick();
  void Hurt();
  void CheckChest();
  void Draw();
  bool Open(int x, int y) const { return x > 0 && y > 0 && x < N - 1 && y < N - 1 && !wall_[y][x]; }
  void RandomCell(int& x, int& y) const;

  bool wall_[N][N];
  std::vector<Foe> foes_;
  std::vector<Shot> shots_;
  int floor_, life_, time_, ticks_, swing_, safe_;
  int px_, py_, dx_, dy_, kx_, ky_, gx_, gy_, cx_, cy_;
  int kills_, wallHits_, blocks_, corners_;
  bool hasKey_, chest_, taken_;
  bool boots_, map_, shield_, wick_;
  std::string message_;
  cocos2d::DrawNode* canvas_;
  cocos2d::Label* status_;
};

}  // puzzle

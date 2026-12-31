// SPDX-License-Identifier: GPL-3.0
#pragma once
#include "PuzzleFieldScene.h"
#include "MahjongLogic.h"
#ifdef _MSC_VER
#pragma execution_character_set("utf-8")  // 日本語の文字列を UTF-8 にする
#endif

namespace puzzle {

class MahjongScene : public PuzzleFieldScene {
public:
  static MahjongScene* create(const std::string& title, const std::string& filename, int index);

protected:
  bool StartPuzzle() override;
  void StopPuzzle() override { done_ = true; unschedule("next"); }
  void ReplaceScene(const int next_index) override;
  void OnKeyPressedUp() override { MoveCursor(0, 1); }
  void OnKeyPressedDown() override { MoveCursor(0, -1); }
  void OnKeyPressedLeft() override { MoveCursor(-1, 0); }
  void OnKeyPressedRight() override { MoveCursor(1, 0); }
  void OnKeyPressedSpace() override { Select(cursor_); }
  void OnKeyPressedEnter() override { Hint(); }
  void OnKeyPressedEscape() override { StopPuzzle(); EscapePuzzle(); }
  std::string GetOperationDescription() override { return "選択>Space 戻す>U ヒント>H 配り直し>R"; }

private:
  void NewGame();
  void Select(int i);
  void Hint();
  void Undo();
  void MoveCursor(int dx, int dy);
  cocos2d::Vec2 Center(int i) const;
  void Refresh();

  MahjongLogic logic_;
  std::mt19937 random_{std::random_device{}()};
  std::vector<cocos2d::Node*> nodes_;
  std::vector<cocos2d::Sprite*> images_;
  std::vector<cocos2d::DrawNode*> frames_;
  cocos2d::Label* status_ = nullptr;
  float min_x_ = 0, min_y_ = 0;              // 配置の中心
  int cursor_ = -1, selected_ = -1, hint_a_ = -1, hint_b_ = -1;
  bool done_ = false;
};

}  // puzzle

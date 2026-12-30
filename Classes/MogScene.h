// SPDX-License-Identifier: GPL-3.0
#pragma once
#include "PuzzleFieldScene.h"
#include "MogLogic.h"
#ifdef _MSC_VER
#pragma execution_character_set("utf-8")  // 日本語の文字列を UTF-8 にする
#endif

namespace puzzle {

class MogScene : public PuzzleFieldScene {
public:
  static MogScene* create(const std::string& title, const std::string& filename, int index);

protected:
  bool StartPuzzle() override;
  void StopPuzzle() override { unschedule("tick"); }
  void ReplaceScene(const int next_index) override;
  void OnKeyPressedUp() override { next_ = MogLogic::kUp; }
  void OnKeyPressedDown() override { next_ = MogLogic::kDown; }
  void OnKeyPressedLeft() override { next_ = MogLogic::kLeft; }
  void OnKeyPressedRight() override { next_ = MogLogic::kRight; }
  void OnKeyPressedSpace() override { next_ = MogLogic::kSleep; }
  void OnKeyPressedEnter() override { Restart(); }
  void OnKeyPressedEscape() override { StopPuzzle(); EscapePuzzle(); }
  std::string GetOperationDescription() override { return "移動>2468 香>Space 再挑戦>Enter 中断>Esc"; }

private:
  void Restart();
  void Tick();
  void Draw();

  MogLogic logic_;
  std::vector<std::string> field_;
  MogLogic::Action next_ = MogLogic::kNone;  // 次のティックで実行する操作
  int wait_ = 0;                             // ミス・クリア表示の残りティック
  int miss_ = 0;
  cocos2d::DrawNode* canvas_ = nullptr;
  cocos2d::Label* status_ = nullptr;
};

}  // puzzle

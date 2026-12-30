// SPDX-License-Identifier: GPL-3.0
#include "MogScene.h"
USING_NS_CC;

namespace puzzle {

MogScene* MogScene::create(const std::string& title, const std::string& filename, int index) {
  MogScene* s = new (std::nothrow) MogScene();
  if (!s) return nullptr;
  s->scenario_title_ = title;
  s->scenario_filename_ = filename;
  s->scenario_class_ = "Mog";
  s->map_index_ = index;
  if (s->init()) { s->autorelease(); return s; }
  delete s;
  return nullptr;
}

bool MogScene::StartPuzzle() {
  FieldMap::Ptr map = sprite_mapper_->GetMap();
  field_.clear();
  for (int y = 0; y < map->Height(); y++) {
    std::string row;
    for (int x = 0; x < map->Width(); x++) row += static_cast<char>(map->Get(x, y));
    field_.push_back(row);
  }
  canvas_ = DrawNode::create();
  addChild(canvas_, 10);
  status_ = Label::createWithTTF("", "fonts/emoir-kaku.ttf", 20);
  if (!status_) return false;
  status_->setPosition(scaler_->GetDisplayPosition(map->Width() / 2, 1));
  addChild(status_, 30);
  SetRepeatable(true);
  repeat_delay_ = 0.2f;
  Restart();
  schedule([this](float) { Tick(); }, 0.15f, "tick");
  return true;
}

void MogScene::ReplaceScene(const int next_index) {
  Scene* scene = MogScene::create(scenario_title_, scenario_filename_, next_index);
  Director::getInstance()->replaceScene(TransitionFade::create(0.5f, scene));
}

void MogScene::Restart() {
  logic_.Load(field_);
  next_ = MogLogic::kNone;
  wait_ = 0;
  Draw();
}

void MogScene::Tick() {
  if (wait_ > 0) {
    if (--wait_ > 0) return;
    if (logic_.IsCleared()) { StopPuzzle(); SetInputEventEnabled(false); OnNextMap(); return; }
    Restart();
    return;
  }
  logic_.Step(next_);
  next_ = MogLogic::kNone;
  if (logic_.IsDead()) { miss_++; wait_ = 8; }
  else if (logic_.IsCleared()) wait_ = 8;
  Draw();
}

void MogScene::Draw() {
  const float c = static_cast<float>(scaler_->GetScaledSize(1));
  canvas_->clear();
  auto at = [&](int x, int y) { return scaler_->GetDisplayPosition(x, y); };
  auto box = [&](int x, int y, float w, float h, float dy, const Color4F& col) {
    const Vec2 p = at(x, y) + Vec2(0, c * dy);
    canvas_->drawSolidRect(p - Vec2(c * w, c * h), p + Vec2(c * w, c * h), col);
  };
  auto dot = [&](int x, int y, float ox, float oy, float r, const Color4F& col) {
    canvas_->drawDot(at(x, y) + Vec2(c * ox, c * oy), c * r, col);
  };

  for (int y = 0; y < logic_.Height(); y++) {
    for (int x = 0; x < logic_.Width(); x++) {
      switch (logic_.Terrain(x, y)) {
        case '#':
          box(x, y, 0.5f, 0.5f, 0, Color4F(0.45f, 0.28f, 0.16f, 1));
          box(x, y, 0.5f, 0.1f, 0.4f, Color4F(0.62f, 0.42f, 0.24f, 1));
          break;
        case 'H':
          box(x, y, 0.04f, 0.5f, 0, Color4F::GRAY);
          for (int i = -1; i <= 1; i++) box(x, y, 0.3f, 0.05f, i * 0.33f, Color4F(0.85f, 0.75f, 0.45f, 1));
          break;
        case 'G':
          box(x, y, 0.45f, 0.1f, -0.4f, Color4F(0.3f, 0.9f, 1, 1));
          dot(x, y, 0, 0, 0.1f, Color4F(0.3f, 0.9f, 1, 1));
          break;
        case 'K':
          dot(x, y, 0, -0.15f, 0.22f, Color4F(0.7f, 0.4f, 0.9f, 1));
          box(x, y, 0.05f, 0.15f, 0.2f, Color4F::WHITE);
          break;
      }
    }
  }
  for (const auto& s : logic_.stones) {
    if (s.blue) {
      // 青晶 (ひし形)
      const Vec2 p = at(s.x, s.y);
      Vec2 v[4] = { p + Vec2(0, c * 0.48f), p + Vec2(c * 0.44f, 0), p - Vec2(0, c * 0.48f), p - Vec2(c * 0.44f, 0) };
      canvas_->drawSolidPoly(v, 4, Color4F(0.15f, 0.55f, 1, 1));
      dot(s.x, s.y, -0.1f, 0.12f, 0.08f, Color4F::WHITE);
    } else {
      dot(s.x, s.y, 0, 0, 0.47f, Color4F(0.55f, 0.55f, 0.52f, 1));
      dot(s.x, s.y, -0.12f, 0.12f, 0.12f, Color4F(0.72f, 0.72f, 0.68f, 1));
    }
  }
  for (const auto& f : logic_.foes) {
    if (!f.alive) continue;
    const Color4F body = f.chaser ? Color4F(0.95f, 0.25f, 0.2f, 1) : Color4F(0.35f, 0.8f, 0.3f, 1);
    dot(f.x, f.y, 0, -0.08f, 0.38f, body);
    if (f.sleep > 0) {
      box(f.x, f.y, 0.22f, 0.03f, 0, Color4F::BLACK);
    } else {
      dot(f.x, f.y, -0.14f, 0.05f, 0.08f, Color4F::BLACK);
      dot(f.x, f.y, 0.14f, 0.05f, 0.08f, Color4F::BLACK);
    }
  }
  // モグ
  const Color4F mole = logic_.IsDead() ? Color4F::GRAY : Color4F(0.75f, 0.55f, 0.4f, 1);
  dot(logic_.px, logic_.py, 0, -0.08f, 0.38f, mole);
  dot(logic_.px, logic_.py, -0.14f, 0.08f, 0.07f, Color4F::BLACK);
  dot(logic_.px, logic_.py, 0.14f, 0.08f, 0.07f, Color4F::BLACK);
  dot(logic_.px, logic_.py, 0, -0.08f, 0.1f, Color4F(1, 0.5f, 0.6f, 1));
  box(logic_.px, logic_.py, 0.3f, 0.08f, 0.32f, Color4F::YELLOW);  // ヘルメット

  const char* message = logic_.IsDead() ? "ミス!" : logic_.IsCleared() ? "クリア!" : "青晶を台座へ";
  status_->setString(StringUtils::format("眠り香%d  ミス%d  %s", logic_.items, miss_, message));
}

}  // puzzle

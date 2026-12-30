// SPDX-License-Identifier: GPL-3.0
#include "LampScene.h"
#include <algorithm>
#include <cstdlib>
USING_NS_CC;

namespace puzzle {

LampScene* LampScene::create(const std::string& title, const std::string& filename, int index) {
  LampScene* s = new (std::nothrow) LampScene();
  if (!s) return nullptr;
  s->scenario_title_ = title;
  s->scenario_filename_ = filename;
  s->scenario_class_ = "Lamp";
  s->map_index_ = index;
  if (s->init()) { s->autorelease(); return s; }
  delete s;
  return nullptr;
}

bool LampScene::StartPuzzle() {
  canvas_ = DrawNode::create();
  addChild(canvas_, 10);
  status_ = Label::createWithTTF("", "fonts/emoir-kaku.ttf", 18);
  if (!status_) return false;
  Size v = Director::getInstance()->getVisibleSize();
  status_->setPosition(Director::getInstance()->getVisibleOrigin() + Vec2(v.width / 2, v.height - 44));
  addChild(status_, 30);
  floor_ = 1; life_ = 3;
  boots_ = map_ = shield_ = wick_ = false;
  SetRepeatable(true);
  NewFloor();
  schedule([this](float) { Tick(); }, 0.1f, "tick");
  return true;
}

void LampScene::RandomCell(int& x, int& y) const {
  do { x = 1 + 2 * (rand() % 9); y = 1 + 2 * (rand() % 9); } while (x + y < 10);
}

void LampScene::NewFloor() {
  // 穴掘り法で迷路を作り、壁を少し抜いて回り道を作る
  for (auto& row : wall_) for (bool& w : row) w = true;
  std::vector<std::pair<int, int>> stack{{1, 1}};
  wall_[1][1] = false;
  const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  while (!stack.empty()) {
    int x = stack.back().first, y = stack.back().second;
    std::vector<int> c;
    for (int i = 0; i < 4; i++) {
      int nx = x + d[i][0] * 2, ny = y + d[i][1] * 2;
      if (nx > 0 && ny > 0 && nx < N - 1 && ny < N - 1 && wall_[ny][nx]) c.push_back(i);
    }
    if (c.empty()) { stack.pop_back(); continue; }
    int i = c[rand() % c.size()];
    wall_[y + d[i][1]][x + d[i][0]] = false;
    wall_[y + d[i][1] * 2][x + d[i][0] * 2] = false;
    stack.push_back({x + d[i][0] * 2, y + d[i][1] * 2});
  }
  for (int n = 0; n < 25; n++) {
    int x = 1 + rand() % (N - 2), y = 1 + rand() % (N - 2);
    if ((x + y) % 2 == 1) wall_[y][x] = false;
  }

  px_ = py_ = 1; dx_ = 1; dy_ = 0;
  RandomCell(kx_, ky_);
  do { RandomCell(gx_, gy_); } while (gx_ == kx_ && gy_ == ky_);
  foes_.clear(); shots_.clear();
  for (int i = 0; i < 2 + floor_; i++) {
    Foe f{0, 0, (floor_ > 1 && i % 3 == 0) ? 1 : 0, 1};
    RandomCell(f.x, f.y);
    foes_.push_back(f);
  }
  if (floor_ == 5) {            // 最上階は主を倒すと鍵が落ちる
    Foe boss{0, 0, 2, 4};
    RandomCell(boss.x, boss.y);
    foes_.push_back(boss);
    kx_ = ky_ = -1;
  }
  time_ = boots_ ? 1200 : 900;
  ticks_ = swing_ = 0; safe_ = 15;
  kills_ = wallHits_ = blocks_ = corners_ = 0;
  hasKey_ = chest_ = taken_ = false;
  message_ = floor_ == 5 ? "霧の主を倒せ" : "鍵を取って扉へ";
  Draw();
}

void LampScene::Move(int dx, int dy) {
  dx_ = dx; dy_ = dy;
  if (Open(px_ + dx, py_ + dy)) { px_ += dx; py_ += dy; }
  if (px_ == kx_ && py_ == ky_) { hasKey_ = true; kx_ = ky_ = -1; }
  if (chest_ && px_ == cx_ && py_ == cy_) {
    chest_ = false; taken_ = true;
    switch (floor_) {
      case 1: boots_ = true;  message_ = "風の靴: 次の階から持ち時間が増える"; break;
      case 2: map_ = true;    message_ = "星図: 霧の中の鍵が光って見える"; break;
      case 3: shield_ = true; message_ = "鏡の外套: どの向きでも灰を防ぐ"; break;
      case 4: wick_ = true;   message_ = "長い灯芯: 灯が2マス先まで届く"; break;
      default: life_++;       message_ = "油つぼ: 命が1増える"; break;
    }
  }
  if (px_ == N - 2 && py_ == 1) corners_ |= 1;
  if (px_ == 1 && py_ == N - 2) corners_ |= 2;
  bool atGate = px_ == gx_ && py_ == gy_;
  if (atGate && !hasKey_ && floor_ == 3) wallHits_ = 100;  // 隠し条件
  CheckChest();
  if (atGate && hasKey_) {
    if (floor_ == 5) { StopPuzzle(); OnNextMap(); return; }
    floor_++;
    NewFloor();
    return;
  }
  Draw();
}

void LampScene::OnKeyPressedSpace() {
  if (swing_ > 0) return;
  swing_ = 3;
  if (!Open(px_ + dx_, py_ + dy_)) wallHits_++;
  for (int r = 1; r <= (wick_ ? 2 : 1); r++) {
    int x = px_ + dx_ * r, y = py_ + dy_ * r;
    if (!Open(x, y)) break;
    for (auto& f : foes_) {
      if (f.x != x || f.y != y) continue;
      if (--f.hp <= 0) {
        kills_++;
        if (f.type == 2) { kx_ = f.x; ky_ = f.y; }
      } else {
        RandomCell(f.x, f.y);
      }
    }
  }
  foes_.erase(std::remove_if(foes_.begin(), foes_.end(), [](const Foe& f) { return f.hp <= 0; }), foes_.end());
  CheckChest();
  Draw();
}

void LampScene::CheckChest() {
  if (chest_ || taken_) return;
  bool ok = false;
  switch (floor_) {
    case 1: ok = kills_ >= 2; break;
    case 2: ok = wallHits_ >= 3; break;
    case 3: ok = wallHits_ >= 100; break;
    case 4: ok = blocks_ >= 2; break;
    case 5: ok = corners_ == 3; break;
  }
  if (ok) { chest_ = true; RandomCell(cx_, cy_); message_ = "どこかで宝箱の音がした"; }
}

void LampScene::Hurt() {
  if (safe_ > 0) return;
  safe_ = 20;
  if (--life_ > 0) { message_ = "痛い!"; return; }
  floor_ = 1; life_ = 3;
  boots_ = map_ = shield_ = wick_ = false;
  NewFloor();
  message_ = "灯が消えた… 1階からやり直し";
}

void LampScene::Tick() {
  ticks_++;
  if (swing_ > 0) swing_--;
  if (safe_ > 0) safe_--;
  if (--time_ <= 0) { safe_ = 0; time_ = 300; Hurt(); }
  const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (auto& f : foes_) {
    if (ticks_ % (f.type == 2 ? 4 : 7) == 0) {
      int i = rand() % 4;
      if (Open(f.x + d[i][0], f.y + d[i][1])) { f.x += d[i][0]; f.y += d[i][1]; }
    }
    if (f.type != 0 && ticks_ % 20 == 0 && (f.x == px_ || f.y == py_)) {
      int sx = (px_ > f.x) - (px_ < f.x), sy = (py_ > f.y) - (py_ < f.y);
      if (sx || sy) shots_.push_back({f.x, f.y, sx, sy});
    }
  }
  if (ticks_ % 2 == 0) {
    for (auto& s : shots_) { s.x += s.dx; s.y += s.dy; }
  }
  for (auto& s : shots_) {
    if (!Open(s.x, s.y)) { s.dx = s.dy = 0; continue; }
    if (s.x != px_ || s.y != py_) continue;
    // 灯を振っていない間は、正面の盾が灰を防ぐ
    if (swing_ == 0 && (shield_ || (s.dx == -dx_ && s.dy == -dy_))) { blocks_++; CheckChest(); }
    else Hurt();
    s.dx = s.dy = 0;
    break;
  }
  shots_.erase(std::remove_if(shots_.begin(), shots_.end(), [](const Shot& s) { return !s.dx && !s.dy; }), shots_.end());
  for (const auto& f : foes_) if (f.x == px_ && f.y == py_) { Hurt(); break; }
  Draw();
}

void LampScene::Draw() {
  Size v = Director::getInstance()->getVisibleSize();
  Vec2 o = Director::getInstance()->getVisibleOrigin();
  float c = std::min(v.width, v.height - 100) / N;
  Vec2 base = o + Vec2((v.width - c * N) / 2, 36);
  auto at = [&](int x, int y) { return base + Vec2((x + 0.5f) * c, (N - y - 0.5f) * c); };
  auto box = [&](int x, int y, float r, const Color4F& col) {
    Vec2 p = at(x, y);
    canvas_->drawSolidRect(p - Vec2(c * r, c * r), p + Vec2(c * r, c * r), col);
  };
  canvas_->clear();
  for (int y = 0; y < N; y++)
    for (int x = 0; x < N; x++)
      box(x, y, 0.5f, wall_[y][x] ? Color4F(0.20f, 0.28f, 0.40f, 1) : Color4F(0.05f, 0.06f, 0.10f, 1));
  box(gx_, gy_, 0.4f, hasKey_ ? Color4F::GREEN : Color4F::GRAY);
  if (kx_ >= 0 && (map_ || floor_ == 1 || floor_ == 5 || std::abs(kx_ - px_) + std::abs(ky_ - py_) < 7))
    canvas_->drawDot(at(kx_, ky_), c * 0.3f, Color4F::YELLOW);
  if (chest_) box(cx_, cy_, 0.3f, Color4F::ORANGE);
  for (const auto& f : foes_)
    canvas_->drawDot(at(f.x, f.y), c * (f.type == 2 ? 0.5f : 0.35f),
                     f.type == 0 ? Color4F(0.6f, 0.8f, 0.9f, 1) : f.type == 1 ? Color4F::RED : Color4F::MAGENTA);
  for (const auto& s : shots_) canvas_->drawDot(at(s.x, s.y), c * 0.15f, Color4F::ORANGE);
  Vec2 p = at(px_, py_), face(static_cast<float>(dx_), static_cast<float>(-dy_));
  canvas_->drawDot(p, c * 0.35f, safe_ % 4 < 2 ? Color4F::WHITE : Color4F::GRAY);
  if (swing_ > 0) {
    canvas_->drawSegment(p, p + face * c * (wick_ ? 2.0f : 1.0f), c * 0.15f, Color4F::YELLOW);
  } else {
    Vec2 side(-face.y, face.x), m = p + face * c * 0.45f;
    canvas_->drawSegment(m - side * c * 0.3f, m + side * c * 0.3f, c * 0.08f, Color4F::GREEN);
  }
  status_->setString(StringUtils::format("%d階  命%d  残り%d秒  %s", floor_, life_, time_ / 10, message_.c_str()));
}

}  // puzzle

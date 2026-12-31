// SPDX-License-Identifier: GPL-3.0
#include "MahjongScene.h"
#include <cmath>
USING_NS_CC;

namespace puzzle {

namespace {
const float kW = 48, kH = 62;        // 牌の大きさ
const float kLiftX = 9, kLiftY = 10; // 1段ごとのずれ (牌の厚み)

const float kShadowX = 7, kShadowY = 9;  // 影のずれ

std::string TileFile(int face) {
  return StringUtils::format("Mahjong/tiles/tile_%02d.png", face);
}
}

MahjongScene* MahjongScene::create(const std::string& title, const std::string& filename, int index) {
  MahjongScene* s = new (std::nothrow) MahjongScene();
  if (!s) return nullptr;
  s->scenario_title_ = title;
  s->scenario_filename_ = filename;
  s->scenario_class_ = "Mahjong";
  s->map_index_ = index;
  if (s->init()) { s->autorelease(); return s; }
  delete s;
  return nullptr;
}

bool MahjongScene::StartPuzzle() {
  FieldMap::Ptr map = sprite_mapper_->GetMap();
  std::vector<std::string> rows;
  for (int y = 0; y < map->Height(); y++) {
    std::string row;
    for (int x = 0; x < map->Width(); x++) row += static_cast<char>(map->Get(x, y));
    rows.push_back(row);
  }
  if (!logic_.Load(rows)) return false;

  float max_x = 0, max_y = 0;
  min_x_ = min_y_ = 100;
  for (const auto& t : logic_.tiles) {
    min_x_ = std::min(min_x_, float(t.x)); max_x = std::max(max_x, float(t.x));
    min_y_ = std::min(min_y_, float(t.y)); max_y = std::max(max_y, float(t.y));
  }
  min_x_ = (min_x_ + max_x) / 2;
  min_y_ = (min_y_ + max_y) / 2;

  auto background = LayerColor::create(Color4B(20, 90, 60, 255), 640, 580);
  background->setPosition(0, 28);
  addChild(background, 1);
  status_ = Label::createWithTTF("", "fonts/emoir-kaku.ttf", 22);
  if (!status_) return false;
  status_->setPosition(Vec2(320, 584));
  addChild(status_, 30);

  // キーボード (文字キー)
  auto keyboard = EventListenerKeyboard::create();
  keyboard->onKeyPressed = [this](EventKeyboard::KeyCode code, Event*) {
    if (done_) return;
    if (code == EventKeyboard::KeyCode::KEY_H) Hint();
    else if (code == EventKeyboard::KeyCode::KEY_U || code == EventKeyboard::KeyCode::KEY_BACKSPACE) Undo();
    else if (code == EventKeyboard::KeyCode::KEY_R) NewGame();
  };
  getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard, this);

  // マウス (クリックはタッチとして届く)
  auto touch = EventListenerTouchOneByOne::create();
  touch->onTouchBegan = [this](Touch* t, Event*) {
    if (done_) return false;
    const Vec2 p = t->getLocation();
    int hit = -1;
    for (int i = 0; i < static_cast<int>(nodes_.size()); i++) {
      if (!logic_.tiles[i].present) continue;
      const Vec2 d = p - Center(i);
      // 重なっている場合は手前 (描画順が後) の牌を選ぶ
      if (std::fabs(d.x) <= kW / 2 && std::fabs(d.y) <= kH / 2 &&
          (hit < 0 || nodes_[i]->getLocalZOrder() > nodes_[hit]->getLocalZOrder())) hit = i;
    }
    if (hit >= 0) { cursor_ = hit; Select(hit); }
    return true;
  };
  getEventDispatcher()->addEventListenerWithSceneGraphPriority(touch, this);

  NewGame();
  return true;
}

void MahjongScene::ReplaceScene(const int next_index) {
  Scene* scene = MahjongScene::create(scenario_title_, scenario_filename_, next_index);
  Director::getInstance()->replaceScene(TransitionFade::create(0.5f, scene));
}

Vec2 MahjongScene::Center(int i) const {
  const auto& t = logic_.tiles[i];
  return Vec2(320 + (t.x - min_x_) * kW + t.z * kLiftX - 14,
              300 - (t.y - min_y_) * kH + t.z * kLiftY);
}

void MahjongScene::NewGame() {
  logic_.Deal(random_);
  for (auto node : nodes_) node->removeFromParent();
  nodes_.clear();
  images_.clear();
  frames_.clear();
  // 画像は 2 倍の解像度で、厚みは表面の左下に描かれている
  const Vec2 image_center(-kLiftX / 2, -kLiftY / 2);
  for (int i = 0; i < static_cast<int>(logic_.tiles.size()); i++) {
    const auto& t = logic_.tiles[i];
    auto node = Node::create();
    node->setPosition(Center(i));
    auto shadow = Sprite::create("Mahjong/tiles/shadow.png");
    auto image = Sprite::create(TileFile(t.face));
    if (!shadow || !image) { CCLOG("tile image not found"); break; }
    shadow->setScale(0.5f);
    shadow->setPosition(image_center - Vec2(kShadowX, kShadowY));
    node->addChild(shadow);
    image->setScale(0.5f);
    image->setPosition(image_center);
    node->addChild(image);
    auto frame = DrawNode::create();
    node->addChild(frame);
    // 下の段、上の行、右の列の順に描く (手前の牌が奥の牌の側面を隠す)
    addChild(node, 2 + t.z * 1000 + t.y * 20 + (19 - t.x));
    nodes_.push_back(node);
    images_.push_back(image);
    frames_.push_back(frame);
  }
  selected_ = hint_a_ = hint_b_ = -1;
  cursor_ = logic_.solution.empty() ? -1 : logic_.solution[0].first;
  Refresh();
}

void MahjongScene::Select(int i) {
  if (done_ || i < 0 || !logic_.IsFree(i)) return;
  hint_a_ = hint_b_ = -1;
  if (selected_ == i) {
    selected_ = -1;
  } else if (selected_ >= 0 && logic_.Remove(selected_, i)) {
    selected_ = -1;
  } else {
    selected_ = i;
  }
  Refresh();
  if (logic_.Remaining() == 0) {
    done_ = true;
    scheduleOnce([this](float) { SetInputEventEnabled(false); OnNextMap(); }, 1.5f, "next");
  }
}

void MahjongScene::Hint() {
  if (done_) return;
  if (!logic_.FindPair(&hint_a_, &hint_b_)) hint_a_ = hint_b_ = -1;
  Refresh();
}

void MahjongScene::Undo() {
  if (!logic_.Undo()) return;
  selected_ = hint_a_ = hint_b_ = -1;
  Refresh();
}

void MahjongScene::MoveCursor(int dx, int dy) {
  if (done_ || cursor_ < 0) return;
  const Vec2 from = Center(cursor_);
  int best = -1;
  float best_score = 0;
  for (int i = 0; i < static_cast<int>(nodes_.size()); i++) {
    if (i == cursor_ || !logic_.IsFree(i)) continue;
    const Vec2 d = Center(i) - from;
    const float along = d.x * dx + d.y * dy;
    if (along <= 8) continue;
    const float score = along + 2 * std::fabs(d.x * dy - d.y * dx);
    if (best < 0 || score < best_score) { best = i; best_score = score; }
  }
  if (best >= 0) { cursor_ = best; Refresh(); }
}

void MahjongScene::Refresh() {
  // カーソルの牌が無くなった場合は、取れる牌へ移す
  if (cursor_ < 0 || !logic_.IsFree(cursor_)) {
    for (int i = 0; i < static_cast<int>(nodes_.size()); i++)
      if (logic_.IsFree(i)) { cursor_ = i; break; }
  }
  const Vec2 half(kW / 2, kH / 2);
  for (int i = 0; i < static_cast<int>(nodes_.size()); i++) {
    nodes_[i]->setVisible(logic_.tiles[i].present);
    if (!logic_.tiles[i].present) continue;
    // 下の段ほど暗くする。取れない牌はわずかに青みがかった色にする
    const int shade = std::min(255, 255 - (3 - logic_.tiles[i].z) * 26);
    Color3B color(shade, shade, shade);
    if (!logic_.IsFree(i)) color = Color3B(shade * 9 / 10, shade * 9 / 10, shade * 95 / 100);
    if (i == hint_a_ || i == hint_b_) color = Color3B(140, 225, 255);
    if (i == selected_) color = Color3B(255, 210, 80);
    images_[i]->setColor(color);
    DrawNode* face = frames_[i];
    face->clear();
    if (i == cursor_) {
      for (int k = 1; k <= 3; k++)
        face->drawRect(-half + Vec2(k, k), half - Vec2(k, k), Color4F(0.9f, 0.1f, 0.1f, 1));
    }
  }
  int a, b;
  const char* message = logic_.Remaining() == 0 ? "クリア!"
      : logic_.FindPair(&a, &b) ? "" : "手詰まり (U:戻す R:配り直し)";
  status_->setString(StringUtils::format("残り %d 枚  %s", logic_.Remaining(), message));
}

}  // puzzle

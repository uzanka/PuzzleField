// SPDX-License-Identifier: GPL-3.0
#include "MogLogic.h"
#include <algorithm>
#include <cstdlib>

namespace puzzle {

namespace {
const int kFallDelay = 2;    // 石がぐらついてから落ちるまでのティック数
const int kFoeInterval = 4;  // 敵が動く間隔
const int kSleepTicks = 40;  // 眠っている時間
const int kSleepRange = 5;   // 眠り香が届く距離
}

void MogLogic::Load(const std::vector<std::string>& rows) {
  rows_ = rows;
  width_ = 0;
  stones.clear();
  foes.clear();
  items = ticks_ = 0;
  dead_ = false;
  for (int y = 0; y < Height(); y++) {
    width_ = std::max(width_, static_cast<int>(rows_[y].size()));
    for (int x = 0; x < static_cast<int>(rows_[y].size()); x++) {
      char& c = rows_[y][x];
      if (c == '@') { px = x; py = y; }
      else if (c == 'B' || c == 'O') stones.push_back({x, y, c == 'B', 0});
      else if (c == 'E' || c == 'F') foes.push_back({x, y, -1, c == 'F', 0, true});
      else continue;
      c = ' ';
    }
  }
}

char MogLogic::Terrain(int x, int y) const {
  if (y < 0 || y >= Height() || x < 0 || x >= width_) return '#';
  return x < static_cast<int>(rows_[y].size()) ? rows_[y][x] : ' ';
}

int MogLogic::StoneAt(int x, int y) const {
  for (int i = 0; i < static_cast<int>(stones.size()); i++)
    if (stones[i].x == x && stones[i].y == y) return i;
  return -1;
}

int MogLogic::FoeAt(int x, int y) const {
  for (int i = 0; i < static_cast<int>(foes.size()); i++)
    if (foes[i].alive && foes[i].x == x && foes[i].y == y) return i;
  return -1;
}

bool MogLogic::Open(int x, int y) const {
  return Terrain(x, y) != '#' && StoneAt(x, y) < 0;
}

bool MogLogic::Supported(int x, int y) const {
  return Terrain(x, y) == 'H' || Terrain(x, y + 1) == 'H' || !Open(x, y + 1);
}

void MogLogic::Control(Action action) {
  if (action == kSleep) {
    if (items <= 0) return;
    items--;
    for (auto& f : foes)
      if (std::abs(f.x - px) + std::abs(f.y - py) <= kSleepRange) f.sleep = kSleepTicks;
    return;
  }
  if (!Supported(px, py)) return;  // 落下中は操作できない
  if (action == kLeft || action == kRight) {
    const int dx = action == kLeft ? -1 : 1;
    const int i = StoneAt(px + dx, py);
    if (i >= 0) {
      // 静止している石だけを、空いているマスへ押せる
      const int nx = px + dx * 2;
      if (stones[i].fall || !Open(nx, py) || Terrain(nx, py) == 'H' || FoeAt(nx, py) >= 0) return;
      stones[i].x = nx;
    }
    if (Open(px + dx, py)) px += dx;
  } else if (action == kUp) {
    if (Terrain(px, py) == 'H' && Open(px, py - 1)) py--;
  } else if (action == kDown) {
    if ((Terrain(px, py) == 'H' || Terrain(px, py + 1) == 'H') && Open(px, py + 1)) py++;
  }
  if (Terrain(px, py) == 'K') { items++; rows_[py][px] = ' '; }
}

void MogLogic::DropStones() {
  // 下の石から処理して、積まれた石がまとめて落ちるようにする
  std::sort(stones.begin(), stones.end(), [](const Stone& a, const Stone& b) {
    return a.y != b.y ? a.y > b.y : a.x < b.x;
  });
  for (auto& s : stones) {
    const int below = s.y + 1;
    if (Terrain(s.x, below) == 'H' || !Open(s.x, below)) { s.fall = 0; continue; }
    if (s.fall < kFallDelay) { s.fall++; continue; }
    s.y = below;
    if (s.x == px && s.y == py) dead_ = true;
    const int i = FoeAt(s.x, s.y);
    if (i >= 0) foes[i].alive = false;
  }
}

void MogLogic::MoveFoes() {
  for (auto& f : foes) {
    if (!f.alive) continue;
    if (!Supported(f.x, f.y)) { f.y++; continue; }
    if (f.sleep > 0 || ticks_ % kFoeInterval != 0) continue;
    if (f.chaser) {
      if (py < f.y && Terrain(f.x, f.y) == 'H' && Open(f.x, f.y - 1)) { f.y--; continue; }
      if (py > f.y && Terrain(f.x, f.y + 1) == 'H' && Open(f.x, f.y + 1)) { f.y++; continue; }
      if (px != f.x) f.dir = px < f.x ? -1 : 1;
      if (Open(f.x + f.dir, f.y)) f.x += f.dir;
    } else {
      // 足場の端や障害物で折り返す
      auto canGo = [&](int d) { return Open(f.x + d, f.y) && Supported(f.x + d, f.y); };
      if (!canGo(f.dir)) f.dir = -f.dir;
      if (canGo(f.dir)) f.x += f.dir;
    }
  }
}

void MogLogic::Touch() {
  for (const auto& f : foes)
    if (f.alive && f.sleep == 0 && f.x == px && f.y == py) dead_ = true;
}

void MogLogic::Step(Action action) {
  if (dead_) return;
  ticks_++;
  for (auto& f : foes)
    if (f.sleep > 0) f.sleep--;
  Control(action);
  Touch();
  DropStones();
  if (!Supported(px, py)) py++;
  if (Terrain(px, py) == 'K') { items++; rows_[py][px] = ' '; }
  Touch();
  MoveFoes();
  Touch();
}

bool MogLogic::IsCleared() const {
  if (dead_) return false;
  bool any = false;
  for (const auto& s : stones) {
    if (!s.blue) continue;
    any = true;
    if (s.fall || Terrain(s.x, s.y) != 'G') return false;
  }
  return any;
}

std::string MogLogic::Key() const {
  std::string k{char(px), char(py), char(items), char(ticks_ % kFoeInterval)};
  for (const auto& s : stones) { k += char(s.x); k += char(s.y); k += char(s.blue); k += char(s.fall); }
  for (const auto& f : foes) {
    k += char(f.alive);
    if (f.alive) { k += char(f.x); k += char(f.y); k += char(f.dir + 1); k += char(f.sleep); }
  }
  return k;
}

}  // puzzle

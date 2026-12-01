#include <string.h>
// Derived from Valters Mednis, MIT (2020). Modified 2026-12-01.
// See third_party/snake/LICENSE and THIRD_PARTY_NOTICES.md.
#include "Arduino.h"
#include "snake.h"

Snake::Snake() {
  reset();
}

void Snake::reset() {
  memset(body, 0, sizeof(body));
  alive = true; bodyLength = 2;
  this->body[Snake::BODY_WIDTH / 4 - 1][Snake::BODY_HEIGHT / 2] = 1;
  this->body[Snake::BODY_WIDTH / 4][Snake::BODY_HEIGHT / 2] = 2;
  this->head.x = Snake::BODY_WIDTH / 4;
  this->head.y = Snake::BODY_HEIGHT / 2;
  this->direction = RIGHT;
  this->turnDirection = this->direction;
}

Position Snake::nextHeadPosition() {
  Position next(this->head);
  switch(this->turnDirection) {
    case UP:
      next.y -= 1;
      break;
    case LEFT:
      next.x -= 1;
      break;
    case DOWN:
      next.y += 1;
      break;
    case RIGHT:
      next.x += 1;
      break;
  }
  return next;
}

void Snake::turn(Direction direction) {
  if((direction + 2) % 4 != this->direction) {
    this->turnDirection = direction;  
  }
}

void Snake::advance() {
  Position nextHead = this->nextHeadPosition();
  this->direction = this->turnDirection;
  if(nextHead.x < 0 || nextHead.y < 0) this->alive = false;
  if(nextHead.x >= Snake::BODY_WIDTH || nextHead.y >= Snake::BODY_HEIGHT) this->alive = false;
  else if(this->body[nextHead.x][nextHead.y] > 1) this->alive = false;

  if(!this->alive) return;
  this->head = nextHead;
  for(int i = 0; i < Snake::BODY_WIDTH; i++) {
    for(int j = 0; j < Snake::BODY_HEIGHT; j++) {
      if(this->body[i][j] > 0) {
        this->body[i][j]--;
      }
    }
  }
  this->body[this->head.x][this->head.y] = this->bodyLength;
}

void Snake::grow() {
  if (bodyLength >= BODY_WIDTH * BODY_HEIGHT) return;
  this->bodyLength++;
  for(int i = 0; i < Snake::BODY_WIDTH; i++) {
    for(int j = 0; j < Snake::BODY_HEIGHT; j++) {
      if(this->body[i][j] > 0) {
        this->body[i][j]++;
      }
    }
  }
}

bool Snake::isAlive() const {
  return this->alive;
}

uint8_t Snake::getPoints() const {
  return this->bodyLength - 2;
}

Position Snake::getHeadPosition() const {
  return this->head;
}

const uint8_t (*Snake::getBody() const)[8] {
  return this->body;
}

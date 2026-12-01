#pragma once

#include <iostream>
#include <ostream>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

enum class Shape {
  Rectangle,
  Box,
  Circle,
};

inline std::string_view getShapeName(Shape shape) {
  // std::string_view over std::string, because shapes lifetime is the ensured
  // to be static bounded

  switch (shape) {
  case Shape::Box:
    return std::string_view("Box");
  case Shape::Circle:
    return std::string_view("Circle");
  case Shape::Rectangle:
    return std::string_view("Rectangle");
  default:
    return std::string_view("Unknown");
  }
}

struct Vector3 {
  double x, y, z;

  Vector3(double x, double y, double z) : x(x), y(y), z(z) {}
};

inline std::ostream &operator<<(std::ostream &os, const Vector3 &vec) {
  return os << "X: " << vec.x << ", Y: " << vec.y << ", Z: " << vec.z;
}

struct Size : public Vector3 {
  // Vector3 value;

  // Size(double x, double y, double z) : value({x, y, z}) {}

  using Vector3::Vector3;
};

struct Position : public Vector3 {
  // Vector3 value;

  // Position(double x, double y, double z) : value({x, y, z}) {}

  using Vector3::Vector3;
};

struct Object {
  double x;
  double y;
  double z;

  Object(double x, double y, double z) : x(x), y(y), z(z) {}
  Object(Object &&other)
      : x(std::exchange(other.x, 0)), y(std::exchange(other.y, 0)),
        z(std::exchange(other.z, 0)) {}

  Object &operator+(const Object &other) {
    this->x += other.x;
    this->y += other.y;
    this->z += other.z;

    return *this;
  }

  Object &operator-(const Object &other) {
    this->x -= other.x;
    this->y -= other.y;
    this->z -= other.z;

    return *this;
  }

  Object &operator*(const Object &other) {
    this->x *= other.x;
    this->y *= other.y;
    this->z *= other.z;

    return *this;
  }

  Object &operator/(const Object &other) {
    if (other.x == 0 || other.y == 0 || other.z == 0)
      return *this;

    this->x /= other.x;
    this->y /= other.y;
    this->z /= other.z;

    return *this;
  }
};

class Pipeline;

using Shape_values = std::variant<Shape, Size, Position>;

struct ShapeData {
  Shape shape;
  std::vector<Shape_values> values;
};

class Shape_Obj {
  Pipeline *pip;

  Shape shape;
  std::vector<Shape_values> values;

public:
  explicit Shape_Obj(Pipeline *pip) : pip(pip) {}

  Shape_Obj *newShape(Shape shape) {
    this->shape = shape;

    values.push_back(shape);

    return this;
  }

  Pipeline *endShape();

  Shape_Obj *withPosition(const Position &position) {
    values.push_back(position);

    return this;
  }

  Shape_Obj *withSize(const Size &size) {
    values.push_back(size);

    return this;
  }

  const std::vector<Shape_values> &getShape() const { return values; }
};

using value = std::variant<ShapeData, Object>;

class Pipeline {
  std::vector<value> values;
  std::vector<ShapeData> shapeValues;

  Vector3 spaceSize{0, 0, 0};

public:
  Pipeline *newPipe() { return this; }

  Shape_Obj addShape() { return Shape_Obj(this); }

  Pipeline *addSpace(Vector3 size) {
    spaceSize = size;
    return this;
  }

  void addShapeData(ShapeData data) { shapeValues.push_back(std::move(data)); }

  Pipeline *addRoom(Object object) {
    values.push_back(std::move(object));
    return this;
  }

  bool pipCompute() { // AABB (Axis Aligned Bounding Box)
    for (const auto &shapeData : shapeValues) {
      Vector3 pos{0, 0, 0};
      Vector3 size{0, 0, 0};

      bool hasPos = false;
      bool hasSize = false;

      for (const auto &value : shapeData.values) {
        std::visit(
            [&](const auto &v) -> void {
              using T = std::decay_t<decltype(v)>;

              if constexpr (std::is_same_v<T, Size>) {
                size = v;
                hasSize = true;
              } else if constexpr (std::is_same_v<T, Position>) {
                pos = v;
                hasPos = true;
              }
            },
            value);
      }

      if (!hasPos || !hasSize)
        return false;

      if (!fitsInSpace(pos, size)) {
        // std::cout << "Shape does not fit!\n";
        return false;
      }
    }

    return true;
  }

  void pipOutput() {
    for (const auto &shapeData : shapeValues) {
      for (const auto &value : shapeData.values) {
        std::visit(
            [](const auto &v) -> void {
              using T = std::decay_t<decltype(v)>;

              if constexpr (std::is_same_v<T, Size>) {
                std::cout << "Size: " << v << '\n';
              } else if constexpr (std::is_same_v<T, Position>) {
                std::cout << "Position: " << v << '\n';
              } else if constexpr (std::is_same_v<T, Shape>) {
                std::cout << "Shape: " << getShapeName(v) << '\n';
              }
            },
            value);
      }
    }
  }

  // Optim: Overload ('+' and '-') operators for looks
  bool fitsInSpace(const Vector3 &position, const Vector3 &size) {
    Vector3 halfSize{
        size.x / 2,
        size.y / 2,
        size.z / 2,
    };

    Vector3 min{position.x - halfSize.x, position.y - halfSize.y,
                position.z - halfSize.z};

    Vector3 max{position.x + halfSize.x, position.y + halfSize.y,
                position.z + halfSize.z};

    return min.x >= 0 && max.x <= spaceSize.x && min.y >= 0 &&
           max.y <= spaceSize.y && min.z >= 0 && max.y <= spaceSize.y;
  }
};

inline Pipeline *Shape_Obj::endShape() {
  ShapeData result{shape, std::move(values)};

  pip->addShapeData(std::move(result));

  return pip;
}

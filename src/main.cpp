#include "../includes/pipeline.hpp"
#include <ios>
#include <iostream>

int main(void) {

  Pipeline pip;

  bool result = pip.newPipe()
                    ->addShape()
                    .newShape(Shape::Circle)
                    ->withPosition({1, 2, 3})
                    ->withSize({1, 2, 2})
                    ->endShape()
                    ->addSpace({10, 0.8, 10})
                    ->pipCompute();

  std::cout << std::boolalpha << result;

  return 0;
}

#ifndef header_general_callable_ALREADY_INCLUDED
#define header_general_callable_ALREADY_INCLUDED

template <typename ReturnType>
class Callable {
public:
  virtual ReturnType call() = 0;
};

#endif

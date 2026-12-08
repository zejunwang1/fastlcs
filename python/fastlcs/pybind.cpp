/**
 * Copyright (c) 2023-present, Zejun Wang.
 * All rights reserved.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <lcs.h>

using namespace fastlcs;
namespace py = pybind11;

class SeqView {
  public:
    SeqView(Tuple* data, size_t size, py::object owner)
      : data_(data), size_(size), owner_(move(owner)) {}

    Tuple& at(size_t i) {
      if (i < 0 || i >= size_)
        throw out_of_range("Invalid index!");
      return data_[i];
    }
    size_t size() const { return size_; }

    Tuple* begin() { return data_; }
    Tuple* end()   { return data_ + size_; }

  private:
    Tuple* data_;
    size_t size_;
    py::object owner_;
};

PYBIND11_MODULE(_fastlcs, m) {
  m.doc() = "An effective tool for solving LCS problems.";

  py::class_<Tuple>(m, "tuple")
    .def(py::init<>())
    .def_readwrite("b1", &Tuple::b1)
    .def_readwrite("b2", &Tuple::b2)
    .def_readwrite("len", &Tuple::len)
    .def("__repr__", [](const Tuple& t) {
      return "tuple(b1=" + to_string(t.b1) + ", b2=" + 
              to_string(t.b2) + ", len=" + to_string(t.len) + ")";
    });

  py::class_<SeqView>(m, "seq_view")
    .def("__len__", &SeqView::size)
    // 返回引用 -> Python 侧修改会写回 C++ 内存
    .def(
      "__getitem__",
      [](SeqView& v, py::ssize_t i) -> Tuple& { return v.at(static_cast<size_t>(i)); },
      py::return_value_policy::reference_internal
    )
    // 迭代器存活期间保持 view 存活
    .def(
      "__iter__",
      [](SeqView& v) {
        return py::make_iterator(
          v.begin(), v.end(), py::return_value_policy::reference_internal
        );
      },
      py::keep_alive<0, 1>()
    );

  m.def("lcs_len_dp", &lcs_len_dp_impl<wchar_t>);
  m.def("lcs_len_map", &lcs_len_map_impl<wchar_t>);
  m.def(
    "lcs_dp",
    [](const wchar_t* a, uint32_t a_len, const wchar_t* b, uint32_t b_len) {
      uint32_t size = 0;
      auto result = lcs_dp_impl<wchar_t>(a, a_len, b, b_len, size);
      py::capsule free_when_done(result, [](void* p) {
        free(p);
      });
      return SeqView(result, size, move(free_when_done));
    }
  );
  m.def(
    "lcs_hirschberg",
    [](const wchar_t* a, uint32_t a_len, const wchar_t* b, uint32_t b_len) {
      uint32_t size = 0;
      auto result = lcs_hirschberg_impl<wchar_t>(a, a_len, b, b_len, size);
      py::capsule free_when_done(result, [](void* p) {
        free(p);
      });
      return SeqView(result, size, move(free_when_done));
    }
  );
  m.def("lcsubstr_dp", &lcsubstr_dp_impl<wchar_t>);
  m.def("lcsubstr_diag", &lcsubstr_diag_impl<wchar_t>);
  m.def("edit_distance", &edit_distance_impl<wchar_t>);
  m.def("edit_distance_k", &edit_distance_k_impl<wchar_t>);
}


/*
 * Copyright (c) 2021 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Licensed under the Apache License, Version 2.0 (the License) {
 * }
 *
 *  you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "result_parcelable.hh"

#include <vector>

namespace pkgmgr_common {
namespace parcel {

void RemoveArgs() {}

void RemoveArg(char *str) {
  if (str == nullptr)
    return;

  free(str);
}

void RemoveArg(int n) {}

template<typename T, typename... SubArgs>
void RemoveArgs(T t, SubArgs... args) {
  RemoveArg(t);
  RemoveArgs(args...);
}

template<typename... Args>
ResultParcelable<Args...>::ResultParcelable(
    std::vector<std::tuple<Args...>>&& args) : args_(std::move(args)) {}

template<typename... Args>
ResultParcelable<Args...>::~ResultParcelable() {
  for (auto& arg : args_) {
    std::apply([](auto&... xs) {
                  (RemoveArgs(xs), ...);
                 }, arg);
  }
}

template<typename... Args>
void ResultParcelable<Args...>::WriteToParcel(
    tizen_base::Parcel* parcel) const {
  WriteInt(parcel, args_.size());

  for (const std::tuple<Args...>& arg : args_) {
    auto tmp_tuple = std::tuple_cat(std::make_tuple(this, parcel), arg);
    std::apply([](const ResultParcelable<Args...> *a,
                      tizen_base::Parcel *parcel, auto&... xs) {
                  (a->WriteArgs(parcel, xs), ...);
                 }, tmp_tuple);
  }
}

template <std::size_t... Ns , typename... Ts>
auto tail_impl(std::index_sequence<Ns...> , std::tuple<Ts...> t) {
  return  std::make_tuple(std::get<Ns+2u>(t)...);
}

template <typename... Ts>
auto tail(std::tuple<Ts...> t) {
  return  tail_impl(std::make_index_sequence<sizeof...(Ts) - 2u>(), t);
}

template<typename... Args>
void ResultParcelable<Args...>::ReadFromParcel(tizen_base::Parcel* parcel) {
  int len = 0;
  ReadInt(parcel, &len);

  for (int i = 0; i < len ; ++i) {
    std::tuple<ResultParcelable<Args...> *, tizen_base::Parcel *, Args...> tmp_tuple;
    std::get<0>(tmp_tuple) = this;
    std::get<1>(tmp_tuple) = parcel;
    std::apply([](ResultParcelable<Args...> *a,
                      tizen_base::Parcel *parcel, auto&... xs) {
                  (a->ReadArgs(parcel, &xs), ...);
                 }, tmp_tuple);
    auto result = tail(tmp_tuple);
    args_.emplace_back(std::move(result));
  }
}

template<typename... Args>
const std::vector<std::tuple<Args...>>& ResultParcelable<Args...>::GetResult() {
  return args_;
}

template<typename... Args>
template<typename T, typename... SubArgs>
void ResultParcelable<Args...>::WriteArgs(
    tizen_base::Parcel* parcel, const T& t, const SubArgs&... args) const {
  WriteArg(parcel, t);
  WriteArgs(parcel, args...);
}

template<typename... Args>
void ResultParcelable<Args...>::WriteArgs(tizen_base::Parcel *parcel) const {}

template<typename... Args>
void ResultParcelable<Args...>::WriteArg(
    tizen_base::Parcel* parcel, const char *str) const {
  WriteString(parcel, str);
}

template<typename... Args>
void ResultParcelable<Args...>::WriteArg(
    tizen_base::Parcel* parcel, const int n) const {
  WriteInt(parcel, n);
}

template<typename... Args>
void ResultParcelable<Args...>::ReadArgs(tizen_base::Parcel* parcel) {}

template<typename... Args>
template<typename T, typename... SubArgs>
void ResultParcelable<Args...>::ReadArgs(
    tizen_base::Parcel* parcel, T* t, SubArgs*... args) {
  ReadArg(parcel, t);
  ReadArgs(parcel, args...);
}

template<typename... Args>
void ResultParcelable<Args...>::ReadArg(
    tizen_base::Parcel* parcel, char **str) {
  ReadString(parcel, str);
}

template<typename... Args>
void ResultParcelable<Args...>::ReadArg(
    tizen_base::Parcel* parcel, int* n) {
  ReadInt(parcel, n);
}

// for unit test
template class ResultParcelable<char *, int>;

}  // namespace parcel
}  // namespace pkgmgr_common

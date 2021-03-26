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

#include "query_parcelable.hh"

#include <vector>

#include "pkgmgrinfo_private.h"

namespace pkgmgr_common {
namespace parcel {

QueryParcelable::QueryParcelable()
    : AbstractParcelable(0, ParcelableType::Query),
    db_type_(AbstractDBHandler::DBType::DB_TYPE_NONE),
    op_type_(AbstractDBHandler::OperationType::OPERATION_TYPE_NONE) {}


QueryParcelable::QueryParcelable(uid_t uid,
    std::pair<int, std::vector<std::string>> query_args,
    AbstractDBHandler::DBType db_type,
    AbstractDBHandler::OperationType op_type)
    : AbstractParcelable(0, ParcelableType::Query),
    query_args_(
        std::vector<std::pair<int, std::vector<std::string>>>{query_args}),
    db_type_(db_type), op_type_(op_type) {}

QueryParcelable::QueryParcelable(uid_t uid,
    std::vector<std::pair<int, std::vector<std::string>>> query_args,
    AbstractDBHandler::DBType db_type,
    AbstractDBHandler::OperationType op_type)
    : AbstractParcelable(uid, ParcelableType::Query),
    query_args_(std::move(query_args)), db_type_(db_type), op_type_(op_type) {}

void QueryParcelable::WriteToParcel(tizen_base::Parcel* parcel) const {
  AbstractParcelable::WriteToParcel(parcel);
  WriteInt(parcel, query_args_.size());
  for (const auto& query_info : query_args_) {
    WriteInt(parcel, query_info.first);
    WriteInt(parcel, query_info.second.size());
    for (const auto& args : query_info.second)
      parcel->WriteString(args);
  }
  WriteInt(parcel, db_type_);
  WriteInt(parcel, op_type_);
}

void QueryParcelable::ReadFromParcel(tizen_base::Parcel* parcel) {
  int query_size = 0;
  int op_type = 0;
  int db_type = 0;

  AbstractParcelable::ReadFromParcel(parcel);
  ReadInt(parcel, &query_size);
  for (int i = 0; i < query_size; ++i) {
    std::vector<std::string> args;
    int index = -1;
    int arg_cnt = 0;
    ReadInt(parcel, &index);
    ReadInt(parcel, &arg_cnt);

    for (int j = 0; j < arg_cnt; ++j) {
      args.push_back(parcel->ReadString());
    }
    query_args_.push_back(
        std::pair<int, std::vector<std::string>>(index, std::move(args)));
  }
  ReadInt(parcel, &db_type);
  db_type_ = static_cast<AbstractDBHandler::DBType>(db_type);
  ReadInt(parcel, &op_type);
  op_type_ = static_cast<AbstractDBHandler::OperationType>(op_type);
}

const std::vector<std::pair<int, std::vector<std::string>>>& QueryParcelable::GetQueryArgs() {
  return query_args_;
}

AbstractDBHandler::DBType QueryParcelable::GetDBType() {
  return db_type_;
}

AbstractDBHandler::OperationType QueryParcelable::GetOpType() {
  return op_type_;
}

}  // namespace parcel
}  // namespace pkgmgr_common

/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms of the
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See the License for the specific language governing permissions and limitations under the License.
 */

/*!
 * \file op_const_def.h
 * \brief xllm-ops compatibility header standing in for opbase's op_host/util/op_const_def.h.
 *
 * ops-transformer (commit e4f2ce30) switched its MC2 tiling code to the opbase-provided
 * NpuArch constants Ops::Base::DAV_xxx in op_host/util/op_const_def.h (ops-transformer PR
 * "MC2:NpuArch常量代数解决静态编译依赖"). The CANN 9.0.0 toolkit used to build xllm-ops
 * ships an older opbase without that header, so the constants are reproduced here as
 * NpuArch enumerators of platform/soc_spec.h, which is exactly what the opbase constants alias.
 * Integer helpers (Ops::Base::CeilDiv / CeilAlign / FloorAlign / FloorDiv) are already provided
 * by this CANN release and must not be redefined here (doing so makes calls ambiguous).
 */

#ifndef OP_HOST_UTIL_OP_CONST_DEF_H
#define OP_HOST_UTIL_OP_CONST_DEF_H

#include "platform/soc_spec.h"

namespace Ops {
namespace Base {
// NPU architecture ids; same type and values as NpuArch in platform/soc_spec.h, so they can be
// used wherever a NpuArch is expected (e.g. NpuArch{Ops::Base::DAV_RESV},
// std::initializer_list<NpuArch>{Ops::Base::DAV_3510, Ops::Base::DAV_RESV}).
constexpr NpuArch DAV_1001 = NpuArch::DAV_1001;
constexpr NpuArch DAV_1002 = NpuArch::DAV_1002;
constexpr NpuArch DAV_1003 = NpuArch::DAV_1003;
constexpr NpuArch DAV_1004 = NpuArch::DAV_1004;
constexpr NpuArch DAV_1999 = NpuArch::DAV_1999;
constexpr NpuArch DAV_2002 = NpuArch::DAV_2002;
constexpr NpuArch DAV_2003 = NpuArch::DAV_2003;
constexpr NpuArch DAV_2004 = NpuArch::DAV_2004;
constexpr NpuArch DAV_2006 = NpuArch::DAV_2006;
constexpr NpuArch DAV_2102 = NpuArch::DAV_2102;
constexpr NpuArch DAV_2103 = NpuArch::DAV_2103;
constexpr NpuArch DAV_2104 = NpuArch::DAV_2104;
constexpr NpuArch DAV_2201 = NpuArch::DAV_2201;
constexpr NpuArch DAV_3002 = NpuArch::DAV_3002;
constexpr NpuArch DAV_3003 = NpuArch::DAV_3003;
constexpr NpuArch DAV_3004 = NpuArch::DAV_3004;
constexpr NpuArch DAV_3102 = NpuArch::DAV_3102;
constexpr NpuArch DAV_3103 = NpuArch::DAV_3103;
constexpr NpuArch DAV_3113 = NpuArch::DAV_3113;
constexpr NpuArch DAV_3502 = NpuArch::DAV_3502;
constexpr NpuArch DAV_3505 = NpuArch::DAV_3505;
constexpr NpuArch DAV_3510 = NpuArch::DAV_3510;
constexpr NpuArch DAV_3801 = NpuArch::DAV_3801;
constexpr NpuArch DAV_5101 = NpuArch::DAV_5101;
constexpr NpuArch DAV_5102 = NpuArch::DAV_5102;
constexpr NpuArch DAV_5161 = NpuArch::DAV_5161;
constexpr NpuArch DAV_9201 = NpuArch::DAV_9201;
constexpr NpuArch DAV_9202 = NpuArch::DAV_9202;
constexpr NpuArch DAV_9301 = NpuArch::DAV_9301;
constexpr NpuArch DAV_RESV = NpuArch::DAV_RESV;
} // namespace Base
} // namespace Ops

#endif // OP_HOST_UTIL_OP_CONST_DEF_H

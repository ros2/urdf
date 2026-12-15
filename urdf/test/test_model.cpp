// Copyright (c) 2026, Open Source Robotics Foundation, Inc.
// All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are met:
//
//    * Redistributions of source code must retain the above copyright
//      notice, this list of conditions and the following disclaimer.
//
//    * Redistributions in binary form must reproduce the above copyright
//      notice, this list of conditions and the following disclaimer in the
//      documentation and/or other materials provided with the distribution.
//
//    * Neither the name of the copyright holder nor the names of its
//      contributors may be used to endorse or promote products derived from
//      this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
// AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
// IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
// ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
// LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
// CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
// SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
// INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
// CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
// ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
// POSSIBILITY OF SUCH DAMAGE.

#include <string>
#include <utility>

#include "gtest/gtest.h"
#include "urdf/model.hpp"

static const char kRobotA[] = "<robot name='a'><link name='a_link'/></robot>";
static const char kRobotB[] = "<robot name='b'><link name='b_link'/></robot>";

TEST(TestModel, move_construct)
{
  urdf::Model model;
  ASSERT_TRUE(model.initString(kRobotA));
  urdf::Model other(std::move(model));
  EXPECT_EQ("a", other.getName());
  ASSERT_NE(nullptr, other.getLink("a_link"));

  // A moved-from model can be loaded again.
  ASSERT_TRUE(model.initString(kRobotB));
  EXPECT_EQ("b", model.getName());
  EXPECT_NE(nullptr, model.getLink("b_link"));
  EXPECT_EQ("a", other.getName());
}

TEST(TestModel, move_assign)
{
  urdf::Model model;
  ASSERT_TRUE(model.initString(kRobotA));
  urdf::Model other;
  other = std::move(model);
  EXPECT_EQ("a", other.getName());
  ASSERT_TRUE(model.initString(kRobotB));
  EXPECT_EQ("b", model.getName());
}

TEST(TestModel, copy)
{
  urdf::Model model;
  ASSERT_TRUE(model.initString(kRobotA));
  urdf::Model copy(model);
  EXPECT_EQ("a", copy.getName());
  ASSERT_TRUE(copy.initString(kRobotB));
  EXPECT_EQ("b", copy.getName());
  EXPECT_EQ("a", model.getName());
}

TEST(TestModel, failed_parse_keeps_model)
{
  urdf::Model model;
  ASSERT_TRUE(model.initString(kRobotA));
  EXPECT_FALSE(model.initString("<robot name='bad'>"));
  EXPECT_EQ("a", model.getName());
  EXPECT_NE(nullptr, model.getLink("a_link"));
}

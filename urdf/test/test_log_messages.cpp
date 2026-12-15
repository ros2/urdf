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

#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>

#include "gtest/gtest.h"
#include "rcutils/logging.h"
#include "urdf/model.hpp"

static std::vector<std::string> g_messages;

static void capture_output(
  const rcutils_log_location_t *, int, const char * name, rcutils_time_point_value_t,
  const char * format, va_list * args)
{
  if (std::string("urdf") != name) {
    return;
  }
  char buffer[1024];
  vsnprintf(buffer, sizeof(buffer), format, *args);
  g_messages.push_back(buffer);
}

class TestLogMessages : public ::testing::Test
{
protected:
  void SetUp() override
  {
    ASSERT_EQ(RCUTILS_RET_OK, rcutils_logging_initialize());
    previous_handler_ = rcutils_logging_get_output_handler();
    rcutils_logging_set_output_handler(capture_output);
    g_messages.clear();
  }

  void TearDown() override
  {
    rcutils_logging_set_output_handler(previous_handler_);
  }

  rcutils_logging_output_handler_t previous_handler_;
};

TEST_F(TestLogMessages, no_trailing_newline)
{
  urdf::Model model;
  EXPECT_FALSE(model.initFile("/this/file/does/not/exist.urdf"));
  EXPECT_FALSE(model.initString("<robot name='bad'>"));
  ASSERT_EQ(2u, g_messages.size());
  for (const std::string & message : g_messages) {
    EXPECT_FALSE(message.empty());
    EXPECT_NE('\n', message.back()) << message;
  }
}

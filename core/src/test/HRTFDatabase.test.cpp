//
// Copyright 2017-2023 Valve Corporation.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//

#include <complex>

#include <catch.hpp>

#include <array.h>
#include <audio_buffer.h>
#include <hrtf_database.h>
#include <hrtf_map.h>
#include <math_functions.h>


TEST_CASE("HRTF database is loaded and parsed correctly.", "[HRTFDatabase]")
{
    ipl::HRTFSettings hrtfSettings{};
    ipl::HRTFDatabase hrtfDatabase(hrtfSettings, 44100, 1024);

    REQUIRE(hrtfDatabase.numHRIRs() == 1250);
    REQUIRE(hrtfDatabase.numSamples() == 200);
}

TEST_CASE("Default HRTF is resampled for sampling rates without HRIR data.", "[HRTFDatabase]")
{
    // Magnitude and phase of an HRIR at a given frequency.
    auto response = [](const ipl::HRTFMap& map, int ear, int index, float frequency, int samplingRate)
    {
        std::complex<double> sum(0.0, 0.0);
        for (auto i = 0; i < map.numSamples(); ++i)
        {
            auto angle = -2.0 * ipl::Math::kPiD * frequency * i / samplingRate;
            sum += static_cast<double>(map.hrtfData()[ear][index][i]) * std::polar(1.0, angle);
        }
        return sum;
    };

    ipl::HRTFMap reference(48000);

    for (auto samplingRate : { 16000, 22050, 32000, 88200, 96000, 192000 })
    {
        ipl::HRTFMap map(samplingRate);

        REQUIRE(map.numHRIRs() == reference.numHRIRs());
        REQUIRE(static_cast<int>(map.hrtfData().size(2)) == map.numSamples());

        for (auto index = 0; index < map.numHRIRs(); index += 50)
        {
            for (auto ear = 0; ear < 2; ++ear)
            {
                for (auto frequency : { 500.0f, 1000.0f, 2000.0f, 4000.0f })
                {
                    auto expected = response(reference, ear, index, frequency, 48000);
                    auto actual = response(map, ear, index, frequency, samplingRate);
                    REQUIRE(std::abs(actual - expected) < 0.05 * std::abs(expected) + 0.01);
                }
            }
        }
    }
}

TEST_CASE("HRTF database can be created at sampling rates without HRIR data.", "[HRTFDatabase]")
{
    for (auto samplingRate : { 8000, 16000, 22050, 32000, 88200, 96000, 192000 })
    {
        ipl::HRTFSettings hrtfSettings{};
        REQUIRE_NOTHROW(ipl::HRTFDatabase(hrtfSettings, samplingRate, 1024));
    }
}

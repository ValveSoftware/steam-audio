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

#include <catch.hpp>

#include <array.h>
#include <audio_buffer.h>
#include <hrtf_database.h>
#include <math_functions.h>
#include <sofa_hrtf_map.h>


TEST_CASE("HRTF database is loaded and parsed correctly.", "[HRTFDatabase]")
{
    ipl::HRTFSettings hrtfSettings{};
    ipl::HRTFDatabase hrtfDatabase(hrtfSettings, 44100, 1024);

    REQUIRE(hrtfDatabase.numHRIRs() == 1250);
    REQUIRE(hrtfDatabase.numSamples() == 200);
}

#if !defined(IPL_OS_IOS) && !defined(IPL_OS_WASM)

TEST_CASE("SOFA HRTF is interpolated towards the correct side of 0 degrees azimuth.", "[HRTFDatabase]")
{
    ipl::HRTFSettings hrtfSettings{};
    hrtfSettings.type = ipl::HRTFMapType::SOFA;
    hrtfSettings.sofaFileName = "../../data/hrtf/cipic_124.sofa";
    ipl::SOFAHRTFMap hrtfMap(hrtfSettings, 44100);

    // A horizontal direction. 0 degrees is straight ahead, positive angles are to the right.
    auto direction = [](float degrees)
    {
        auto radians = degrees * ipl::Math::kDegreesToRadians;
        return ipl::Vector3f(sinf(radians), 0.0f, -cosf(radians));
    };

    // In front of the listener, this data set contains a measurement every 5 degrees.
    auto front = hrtfMap.nearestHRIR(direction(0.0f));

    for (auto side : { -5.0f, 5.0f })
    {
        auto neighbor = hrtfMap.nearestHRIR(direction(side));

        for (auto t : { 0.1f, 0.2f, 0.4f, 0.6f, 0.8f })
        {
            int indices[8];
            float weights[8];
            hrtfMap.interpolatedHRIRWeights(direction(t * side), indices, weights);

            auto frontWeight = 0.0f;
            auto neighborWeight = 0.0f;
            for (auto i = 0; i < 8; ++i)
            {
                if (indices[i] == front)
                    frontWeight += weights[i];
                else if (indices[i] == neighbor)
                    neighborWeight += weights[i];
            }

            INFO("direction: " << t * side << " degrees");
            CHECK(frontWeight == Approx(1.0f - t).epsilon(1e-3));
            CHECK(neighborWeight == Approx(t).epsilon(1e-3));
        }
    }
}

#endif

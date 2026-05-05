/******************************************************************************
    Copyright (C) 2023 by OBS Studio Contributors

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 2 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
******************************************************************************/

#include <cassert>
#include <cstdio>
#include <vector>
#include <string>
#include "HealthCheckRules.hpp"

using namespace HealthCheckRules;

#define TEST_ASSERT(condition, message)                                                         \
	do {                                                                                        \
		if (!(condition)) {                                                                       \
			fprintf(stderr, "FAILED: %s at line %d: %s\n", __FUNCTION__, __LINE__, message); \
			return 1;                                                                             \
		}                                                                                         \
	} while (0)

static int test_check_output_path_writable()
{
	printf("\n=== Testing CheckOutputPathWritable ===\n");

	{
		OutputPathResult result = CheckOutputPathWritable(false, false, true, "");
		TEST_ASSERT(result.result.passed == true, "FFmpeg URL output should pass");
		TEST_ASSERT(result.result.severity == Severity::Info, "FFmpeg URL output should be Info");
		printf("  [PASS] FFmpeg URL output bypasses path check\n");
	}

	{
		OutputPathResult result = CheckOutputPathWritable(false, false, false, "");
		TEST_ASSERT(result.result.passed == false, "Empty path should fail");
		TEST_ASSERT(result.result.severity == Severity::Error, "Empty path should be Error");
		TEST_ASSERT(result.result.IsBlocking() == true, "Empty path should block recording");
		printf("  [PASS] Empty path returns Error and blocks recording\n");
	}

	{
		OutputPathResult result = CheckOutputPathWritable(false, false, false, "/invalid/path");
		TEST_ASSERT(result.result.passed == false, "Non-existent path should fail");
		TEST_ASSERT(result.result.severity == Severity::Error, "Non-existent path should be Error");
		TEST_ASSERT(result.result.IsBlocking() == true, "Non-existent path should block recording");
		printf("  [PASS] Non-existent path returns Error and blocks recording\n");
	}

	{
		OutputPathResult result = CheckOutputPathWritable(true, false, false, "/readonly/path");
		TEST_ASSERT(result.result.passed == false, "Unwritable path should fail");
		TEST_ASSERT(result.result.severity == Severity::Error, "Unwritable path should be Error");
		TEST_ASSERT(result.result.IsBlocking() == true, "Unwritable path should block recording");
		printf("  [PASS] Unwritable path returns Error and blocks recording\n");
	}

	{
		OutputPathResult result = CheckOutputPathWritable(true, true, false, "/valid/path");
		TEST_ASSERT(result.result.passed == true, "Valid path should pass");
		TEST_ASSERT(result.result.severity == Severity::Info, "Valid path should be Info");
		TEST_ASSERT(result.result.IsBlocking() == false, "Valid path should not block recording");
		printf("  [PASS] Valid path passes\n");
	}

	printf("  All output path tests passed!\n");
	return 0;
}

static int test_check_disk_space()
{
	printf("\n=== Testing CheckDiskSpace ===\n");

	const uint64_t required = MINIMUM_SPACE_BYTES;
	const uint64_t insufficient = 100ULL * MBYTE;
	const uint64_t sufficient = 1024ULL * MBYTE;

	{
		DiskSpaceResult result = CheckDiskSpace(sufficient, required, true);
		TEST_ASSERT(result.result.passed == true, "FFmpeg URL output should pass");
		printf("  [PASS] FFmpeg URL output bypasses disk space check\n");
	}

	{
		DiskSpaceResult result = CheckDiskSpace(0, required, false);
		TEST_ASSERT(result.result.passed == false, "Zero disk space should fail");
		TEST_ASSERT(result.result.severity == Severity::Error, "Zero disk space should be Error");
		TEST_ASSERT(result.result.IsBlocking() == true, "Zero disk space should block recording");
		printf("  [PASS] Zero disk space returns Error and blocks recording\n");
	}

	{
		DiskSpaceResult result = CheckDiskSpace(insufficient, required, false);
		TEST_ASSERT(result.result.passed == false, "Insufficient space should fail");
		TEST_ASSERT(result.result.severity == Severity::Error, "Insufficient space should be Error");
		TEST_ASSERT(result.result.IsBlocking() == true, "Insufficient space should block recording");
		TEST_ASSERT(result.freeSpaceMB == 100, "Free space MB should be 100");
		TEST_ASSERT(result.requiredSpaceMB == MINIMUM_SPACE_MB, "Required space MB should be 500");
		printf("  [PASS] Insufficient space returns Error and blocks recording\n");
	}

	{
		DiskSpaceResult result = CheckDiskSpace(sufficient, required, false);
		TEST_ASSERT(result.result.passed == true, "Sufficient space should pass");
		TEST_ASSERT(result.result.severity == Severity::Info, "Sufficient space should be Info");
		TEST_ASSERT(result.result.IsBlocking() == false, "Sufficient space should not block recording");
		TEST_ASSERT(result.freeSpaceMB == 1024, "Free space MB should be 1024");
		printf("  [PASS] Sufficient space passes\n");
	}

	TEST_ASSERT(GetMinimumRequiredSpace() == MINIMUM_SPACE_BYTES, "Minimum required space should be 500MB");
	printf("  [PASS] GetMinimumRequiredSpace returns 500MB\n");

	printf("  All disk space tests passed!\n");
	return 0;
}

static int test_check_scene_not_empty()
{
	printf("\n=== Testing CheckSceneNotEmpty ===\n");

	{
		CheckResult result = CheckSceneNotEmpty(0);
		TEST_ASSERT(result.passed == false, "Empty scene should fail");
		TEST_ASSERT(result.severity == Severity::Warning, "Empty scene should be Warning");
		TEST_ASSERT(result.IsBlocking() == false, "Empty scene should NOT block recording");
		TEST_ASSERT(result.type == CheckType::SceneNotEmpty, "Type should be SceneNotEmpty");
		printf("  [PASS] Empty scene returns Warning (not blocking)\n");
	}

	{
		CheckResult result = CheckSceneNotEmpty(1);
		TEST_ASSERT(result.passed == true, "Scene with 1 item should pass");
		TEST_ASSERT(result.severity == Severity::Info, "Scene with 1 item should be Info");
		TEST_ASSERT(result.IsBlocking() == false, "Scene with 1 item should not block");
		printf("  [PASS] Scene with 1 item passes\n");
	}

	{
		CheckResult result = CheckSceneNotEmpty(5);
		TEST_ASSERT(result.passed == true, "Scene with 5 items should pass");
		TEST_ASSERT(result.severity == Severity::Info, "Scene with 5 items should be Info");
		printf("  [PASS] Scene with 5 items passes\n");
	}

	printf("  All scene tests passed!\n");
	return 0;
}

static int test_check_encoder_available()
{
	printf("\n=== Testing CheckEncoderAvailable ===\n");

	{
		CheckResult result = CheckEncoderAvailable(true, false);
		TEST_ASSERT(result.passed == false, "Unconfigured encoder should fail");
		TEST_ASSERT(result.severity == Severity::Warning, "Unconfigured encoder should be Warning");
		TEST_ASSERT(result.IsBlocking() == false, "Unconfigured encoder should NOT block recording");
		printf("  [PASS] Unconfigured encoder returns Warning (not blocking)\n");
	}

	{
		CheckResult result = CheckEncoderAvailable(false, true);
		TEST_ASSERT(result.passed == false, "Unavailable encoder should fail");
		TEST_ASSERT(result.severity == Severity::Error, "Unavailable encoder should be Error");
		TEST_ASSERT(result.IsBlocking() == true, "Unavailable encoder should block recording");
		printf("  [PASS] Unavailable encoder returns Error (blocking)\n");
	}

	{
		CheckResult result = CheckEncoderAvailable(true, true);
		TEST_ASSERT(result.passed == true, "Available encoder should pass");
		TEST_ASSERT(result.severity == Severity::Info, "Available encoder should be Info");
		TEST_ASSERT(result.IsBlocking() == false, "Available encoder should not block");
		printf("  [PASS] Available encoder passes\n");
	}

	printf("  All encoder tests passed!\n");
	return 0;
}

static int test_error_blocking()
{
	printf("\n=== Testing Error Blocking Logic ===\n");

	{
		std::vector<CheckResult> results;
		TEST_ASSERT(ShouldBlockRecording(results) == false, "Empty results should not block");
		TEST_ASSERT(AllPassed(results) == true, "Empty results should be considered AllPassed");
		printf("  [PASS] Empty results do not block\n");
	}

	{
		std::vector<CheckResult> results;
		results.push_back(CheckResult(CheckType::OutputPathWritable, Severity::Error, false));
		results.push_back(CheckResult(CheckType::DiskSpace, Severity::Info, true));

		TEST_ASSERT(HasErrors(results) == true, "Results with Error should have errors");
		TEST_ASSERT(ShouldBlockRecording(results) == true, "Results with Error should block recording");
		TEST_ASSERT(CanContinueWithWarnings(results) == false, "Results with Error cannot continue");
		TEST_ASSERT(AllPassed(results) == false, "Results with Error are not AllPassed");
		printf("  [PASS] Error blocks recording\n");
	}

	{
		std::vector<CheckResult> results;
		results.push_back(CheckResult(CheckType::OutputPathWritable, Severity::Info, true));
		results.push_back(CheckResult(CheckType::DiskSpace, Severity::Info, true));
		results.push_back(CheckResult(CheckType::EncoderAvailable, Severity::Info, true));

		TEST_ASSERT(HasErrors(results) == false, "All passed results have no errors");
		TEST_ASSERT(HasWarnings(results) == false, "All passed results have no warnings");
		TEST_ASSERT(ShouldBlockRecording(results) == false, "All passed results should not block");
		TEST_ASSERT(AllPassed(results) == true, "All passed results are AllPassed");
		printf("  [PASS] All passed results do not block\n");
	}

	printf("  All error blocking tests passed!\n");
	return 0;
}

static int test_warning_continue()
{
	printf("\n=== Testing Warning Continue Logic ===\n");

	{
		std::vector<CheckResult> results;
		results.push_back(CheckResult(CheckType::SceneNotEmpty, Severity::Warning, false));
		results.push_back(CheckResult(CheckType::OutputPathWritable, Severity::Info, true));

		TEST_ASSERT(HasErrors(results) == false, "Warning-only results have no errors");
		TEST_ASSERT(HasWarnings(results) == true, "Warning-only results have warnings");
		TEST_ASSERT(ShouldBlockRecording(results) == false, "Warning-only results should NOT block");
		TEST_ASSERT(CanContinueWithWarnings(results) == true, "Warning-only results can continue");
		TEST_ASSERT(AllPassed(results) == false, "Warning-only results are not AllPassed");
		printf("  [PASS] Warning-only results allow continue\n");
	}

	{
		std::vector<CheckResult> results;
		results.push_back(CheckResult(CheckType::EncoderAvailable, Severity::Warning, false));
		results.push_back(CheckResult(CheckType::SceneNotEmpty, Severity::Warning, false));

		TEST_ASSERT(HasErrors(results) == false, "Multiple warnings have no errors");
		TEST_ASSERT(HasWarnings(results) == true, "Multiple warnings have warnings");
		TEST_ASSERT(ShouldBlockRecording(results) == false, "Multiple warnings should NOT block");
		TEST_ASSERT(CanContinueWithWarnings(results) == true, "Multiple warnings can continue");
		printf("  [PASS] Multiple warnings allow continue\n");
	}

	{
		std::vector<CheckResult> results;
		results.push_back(CheckResult(CheckType::OutputPathWritable, Severity::Error, false));
		results.push_back(CheckResult(CheckType::SceneNotEmpty, Severity::Warning, false));

		TEST_ASSERT(HasErrors(results) == true, "Mixed error+warning has errors");
		TEST_ASSERT(HasWarnings(results) == true, "Mixed error+warning has warnings");
		TEST_ASSERT(ShouldBlockRecording(results) == true, "Mixed error+warning blocks recording");
		TEST_ASSERT(CanContinueWithWarnings(results) == false, "Mixed error+warning cannot continue");
		printf("  [PASS] Error + Warning blocks recording\n");
	}

	{
		TEST_ASSERT(ShouldBlockRecording(true) == true, "ShouldBlockRecording(true) returns true");
		TEST_ASSERT(ShouldBlockRecording(false) == false, "ShouldBlockRecording(false) returns false");
		TEST_ASSERT(CanContinueWithWarnings(false, true) == true, "No error + warning can continue");
		TEST_ASSERT(CanContinueWithWarnings(true, true) == false, "Error + warning cannot continue");
		TEST_ASSERT(CanContinueWithWarnings(false, false) == false, "No error + no warning cannot continue");
		printf("  [PASS] Simple bool API works correctly\n");
	}

	printf("  All warning continue tests passed!\n");
	return 0;
}

static int test_severity_conversion()
{
	printf("\n=== Testing Severity and Type Values ===\n");

	{
		CheckResult result(CheckType::OutputPathWritable, Severity::Info, true);
		TEST_ASSERT(result.type == CheckType::OutputPathWritable, "Type matches OutputPathWritable");
		TEST_ASSERT(result.severity == Severity::Info, "Severity matches Info");
		TEST_ASSERT(result.passed == true, "Passed is true");
		TEST_ASSERT(result.IsBlocking() == false, "Info severity is not blocking");
		printf("  [PASS] Info severity is not blocking\n");
	}

	{
		CheckResult result(CheckType::DiskSpace, Severity::Warning, false);
		TEST_ASSERT(result.severity == Severity::Warning, "Severity matches Warning");
		TEST_ASSERT(result.passed == false, "Passed is false");
		TEST_ASSERT(result.IsBlocking() == false, "Warning severity is not blocking");
		printf("  [PASS] Warning severity is not blocking\n");
	}

	{
		CheckResult result(CheckType::EncoderAvailable, Severity::Error, false);
		TEST_ASSERT(result.severity == Severity::Error, "Severity matches Error");
		TEST_ASSERT(result.passed == false, "Passed is false");
		TEST_ASSERT(result.IsBlocking() == true, "Error severity IS blocking");
		printf("  [PASS] Error severity IS blocking\n");
	}

	{
		CheckResult result(CheckType::AudioDeviceValid, Severity::Error, true);
		TEST_ASSERT(result.IsBlocking() == false, "Error + passed is NOT blocking");
		printf("  [PASS] Error severity with passed=true is not blocking\n");
	}

	printf("  All severity tests passed!\n");
	return 0;
}

static int test_vector_helpers()
{
	printf("\n=== Testing Vector Helper Functions ===\n");

	{
		std::vector<OutputPathResult> results;
		OutputPathResult r;
		r.result = CheckResult(CheckType::OutputPathWritable, Severity::Error, false);
		results.push_back(r);

		TEST_ASSERT(HasErrors(results) == true, "OutputPathResult vector detects error");
		TEST_ASSERT(ShouldBlockRecording(results) == true, "OutputPathResult vector blocks on error");
		TEST_ASSERT(AllPassed(results) == false, "OutputPathResult vector with error is not AllPassed");
		printf("  [PASS] OutputPathResult vector helpers work\n");
	}

	{
		std::vector<DiskSpaceResult> results;
		DiskSpaceResult r;
		r.result = CheckResult(CheckType::DiskSpace, Severity::Warning, false);
		results.push_back(r);

		TEST_ASSERT(HasWarnings(results) == true, "DiskSpaceResult vector detects warning");
		TEST_ASSERT(CanContinueWithWarnings(results) == true, "DiskSpaceResult vector allows continue");
		printf("  [PASS] DiskSpaceResult vector helpers work\n");
	}

	{
		std::vector<OutputPathResult> allPassed;
		OutputPathResult r;
		r.result = CheckResult(CheckType::OutputPathWritable, Severity::Info, true);
		allPassed.push_back(r);

		TEST_ASSERT(HasErrors(allPassed) == false, "All passed OutputPathResult has no errors");
		TEST_ASSERT(HasWarnings(allPassed) == false, "All passed OutputPathResult has no warnings");
		TEST_ASSERT(ShouldBlockRecording(allPassed) == false, "All passed OutputPathResult does not block");
		TEST_ASSERT(AllPassed(allPassed) == true, "All passed OutputPathResult is AllPassed");
		printf("  [PASS] All passed OutputPathResult helpers work\n");
	}

	printf("  All vector helper tests passed!\n");
	return 0;
}

int main()
{
	printf("========================================\n");
	printf("  HealthCheckRules Unit Tests\n");
	printf("========================================\n");

	int failed = 0;

	failed += test_check_output_path_writable();
	failed += test_check_disk_space();
	failed += test_check_scene_not_empty();
	failed += test_check_encoder_available();
	failed += test_error_blocking();
	failed += test_warning_continue();
	failed += test_severity_conversion();
	failed += test_vector_helpers();

	printf("\n========================================\n");
	if (failed == 0) {
		printf("  All tests PASSED!\n");
	} else {
		printf("  %d test(s) FAILED!\n", failed);
	}
	printf("========================================\n");

	return failed;
}

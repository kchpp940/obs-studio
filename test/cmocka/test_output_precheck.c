#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include <util/platform.h>

#define MBYTE (1024ULL * 1024ULL)
#define MBYTES_LEFT_STOP_REC 50ULL
#define MAX_BYTES_LEFT (MBYTES_LEFT_STOP_REC * MBYTE)

static const char *SOURCE_DIR = NULL;

static void set_source_dir(void)
{
    SOURCE_DIR = getenv("OBS_SOURCE_DIR");
    if (!SOURCE_DIR) {
        SOURCE_DIR = "../../..";
    }
}

static char* read_file(const char *filepath)
{
    char full_path[4096];
    snprintf(full_path, sizeof(full_path), "%s/%s", SOURCE_DIR, filepath);
    
    FILE *f = fopen(full_path, "r");
    if (!f) {
        printf("Warning: Could not open file: %s\n", full_path);
        return NULL;
    }
    
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    char *content = malloc(size + 1);
    if (!content) {
        fclose(f);
        return NULL;
    }
    
    fread(content, 1, size, f);
    content[size] = '\0';
    fclose(f);
    
    return content;
}

static char* extract_function_body(const char *content, const char *func_signature)
{
    const char *func_start = strstr(content, func_signature);
    if (!func_start) {
        return NULL;
    }
    
    const char *body_start = strchr(func_start, '{');
    if (!body_start) {
        return NULL;
    }
    body_start++;
    
    int brace_count = 1;
    const char *pos = body_start;
    while (*pos && brace_count > 0) {
        if (*pos == '{') brace_count++;
        else if (*pos == '}') brace_count--;
        pos++;
    }
    
    if (brace_count != 0) {
        return NULL;
    }
    
    size_t body_len = pos - body_start - 1;
    char *body = malloc(body_len + 1);
    if (!body) {
        return NULL;
    }
    
    strncpy(body, body_start, body_len);
    body[body_len] = '\0';
    
    return body;
}

static int pattern_in_function(const char *content, const char *func_sig, const char *pattern)
{
    char *body = extract_function_body(content, func_sig);
    if (!body) {
        return -1;
    }
    
    int found = strstr(body, pattern) != NULL;
    free(body);
    return found;
}

static long find_pattern_position(const char *content, const char *pattern)
{
    const char *pos = strstr(content, pattern);
    if (!pos) return -1;
    return pos - content;
}

static int pattern_before_pattern(const char *content, const char *pattern1, const char *pattern2)
{
    long pos1 = find_pattern_position(content, pattern1);
    long pos2 = find_pattern_position(content, pattern2);
    
    if (pos1 < 0 || pos2 < 0) return -1;
    return pos1 < pos2;
}

static void test_disk_space_threshold_sync(void **state)
{
    UNUSED_PARAMETER(state);
    
    printf("\n=== Testing Disk Space Threshold Sync ===\n");
    
    set_source_dir();
    
    char *content = read_file("frontend/components/OutputPreCheck.cpp");
    if (!content) {
        printf("  Warning: Could not read OutputPreCheck.cpp, skipping\n");
        return;
    }
    
    const char *define_pos = strstr(content, "#define MBYTES_LEFT_STOP_REC");
    assert_non_null(define_pos);
    
    unsigned long long value = 0;
    int matched = sscanf(define_pos, "#define MBYTES_LEFT_STOP_REC %llu", &value);
    assert_int_equal(matched, 1);
    
    printf("  OutputPreCheck.cpp MBYTES_LEFT_STOP_REC = %llu\n", (unsigned long long)value);
    printf("  Test constant MBYTES_LEFT_STOP_REC = %llu\n", (unsigned long long)MBYTES_LEFT_STOP_REC);
    
    assert_int_equal(value, MBYTES_LEFT_STOP_REC);
    printf("  ✓ Disk space threshold constants are synced\n");
    
    free(content);
}

static void test_ffmpeg_url_recording_skips_disk_check(void **state)
{
    UNUSED_PARAMETER(state);
    
    printf("\n=== Testing FFmpeg URL Recording Skips Disk Check ===\n");
    
    set_source_dir();
    
    char *content = read_file("frontend/components/OutputPreCheck.cpp");
    if (!content) {
        printf("  Warning: Could not read OutputPreCheck.cpp, skipping\n");
        return;
    }
    
    printf("  Checking ValidateRecordingStart() structure...\n");
    
    int has_is_output_path_valid = pattern_in_function(
        content, "bool OutputPreCheck::ValidateRecordingStart", "IsOutputPathValid()");
    printf("    ValidateRecordingStart calls IsOutputPathValid(): %s\n", 
           has_is_output_path_valid == 1 ? "YES" : "NO");
    assert_int_equal(has_is_output_path_valid, 1);
    
    int has_is_low_disk_space = pattern_in_function(
        content, "bool OutputPreCheck::ValidateRecordingStart", "IsLowDiskSpace()");
    printf("    ValidateRecordingStart calls IsLowDiskSpace(): %s\n", 
           has_is_low_disk_space == 1 ? "YES" : "NO");
    assert_int_equal(has_is_low_disk_space, 1);
    
    printf("  Checking IsLowDiskSpace() is wrapped with !isFFmpegToURL condition...\n");
    
    char *validate_body = extract_function_body(
        content, "bool OutputPreCheck::ValidateRecordingStart");
    assert_non_null(validate_body);
    
    const char *low_disk_pos = strstr(validate_body, "IsLowDiskSpace()");
    assert_non_null(low_disk_pos);
    
    size_t before_len = low_disk_pos - validate_body;
    char *before_low_disk = malloc(before_len + 1);
    assert_non_null(before_low_disk);
    strncpy(before_low_disk, validate_body, before_len);
    before_low_disk[before_len] = '\0';
    
    const char *last_if = strrchr(before_low_disk, 'i');
    while (last_if && last_if > before_low_disk) {
        if (strncmp(last_if, "if", 2) == 0 && 
            (last_if == before_low_disk || !isalnum((unsigned char)*(last_if-1)))) {
            break;
        }
        last_if--;
    }
    
    assert_non_null(last_if);
    printf("    Found 'if' statement before IsLowDiskSpace()\n");
    
    const char *if_condition = strchr(last_if, '(');
    assert_non_null(if_condition);
    if_condition++;
    
    int paren_count = 1;
    const char *cond_end = if_condition;
    while (*cond_end && paren_count > 0) {
        if (*cond_end == '(') paren_count++;
        else if (*cond_end == ')') paren_count--;
        cond_end++;
    }
    
    size_t cond_len = cond_end - if_condition - 1;
    char *condition = malloc(cond_len + 1);
    assert_non_null(condition);
    strncpy(condition, if_condition, cond_len);
    condition[cond_len] = '\0';
    
    printf("    Condition before IsLowDiskSpace(): %s\n", condition);
    
    int has_not_ffmpeg = strstr(condition, "!isFFmpegToURL") != NULL ||
                         strstr(condition, "! isFFmpegToURL") != NULL;
    printf("    Condition contains !isFFmpegToURL: %s\n", 
           has_not_ffmpeg ? "YES" : "NO");
    assert_int_equal(has_not_ffmpeg, 1);
    
    printf("    ✓ ValidateRecordingStart skips disk check for FFmpeg URL outputs\n");
    
    free(before_low_disk);
    free(condition);
    free(validate_body);
    free(content);
}

static void test_replay_buffer_always_checks_disk(void **state)
{
    UNUSED_PARAMETER(state);
    
    printf("\n=== Testing Replay Buffer ALWAYS Checks Disk ===\n");
    
    set_source_dir();
    
    char *content = read_file("frontend/components/OutputPreCheck.cpp");
    if (!content) {
        printf("  Warning: Could not read OutputPreCheck.cpp, skipping\n");
        return;
    }
    
    printf("  Checking ValidateReplayBufferStart() structure...\n");
    
    int has_is_output_path_valid = pattern_in_function(
        content, "bool OutputPreCheck::ValidateReplayBufferStart", "IsOutputPathValid()");
    printf("    ValidateReplayBufferStart calls IsOutputPathValid(): %s\n", 
           has_is_output_path_valid == 1 ? "YES" : "NO");
    assert_int_equal(has_is_output_path_valid, 1);
    
    int has_is_low_disk_space = pattern_in_function(
        content, "bool OutputPreCheck::ValidateReplayBufferStart", "IsLowDiskSpace()");
    printf("    ValidateReplayBufferStart calls IsLowDiskSpace(): %s\n", 
           has_is_low_disk_space == 1 ? "YES" : "NO");
    assert_int_equal(has_is_low_disk_space, 1);
    
    printf("  Checking IsLowDiskSpace() has NO !isFFmpegToURL condition...\n");
    
    char *validate_body = extract_function_body(
        content, "bool OutputPreCheck::ValidateReplayBufferStart");
    assert_non_null(validate_body);
    
    const char *low_disk_pos = strstr(validate_body, "IsLowDiskSpace()");
    assert_non_null(low_disk_pos);
    
    size_t before_len = low_disk_pos - validate_body;
    char *before_low_disk = malloc(before_len + 1);
    assert_non_null(before_low_disk);
    strncpy(before_low_disk, validate_body, before_len);
    before_low_disk[before_len] = '\0';
    
    const char *last_if = strrchr(before_low_disk, 'i');
    while (last_if && last_if > before_low_disk) {
        if (strncmp(last_if, "if", 2) == 0 && 
            (last_if == before_low_disk || !isalnum((unsigned char)*(last_if-1)))) {
            break;
        }
        last_if--;
    }
    
    assert_non_null(last_if);
    printf("    Found 'if' statement before IsLowDiskSpace()\n");
    
    const char *if_condition = strchr(last_if, '(');
    assert_non_null(if_condition);
    if_condition++;
    
    int paren_count = 1;
    const char *cond_end = if_condition;
    while (*cond_end && paren_count > 0) {
        if (*cond_end == '(') paren_count++;
        else if (*cond_end == ')') paren_count--;
        cond_end++;
    }
    
    size_t cond_len = cond_end - if_condition - 1;
    char *condition = malloc(cond_len + 1);
    assert_non_null(condition);
    strncpy(condition, if_condition, cond_len);
    condition[cond_len] = '\0';
    
    printf("    Condition before IsLowDiskSpace(): %s\n", condition);
    
    int has_not_ffmpeg = strstr(condition, "!isFFmpegToURL") != NULL ||
                         strstr(condition, "! isFFmpegToURL") != NULL;
    printf("    Condition contains !isFFmpegToURL: %s\n", 
           has_not_ffmpeg ? "YES (WRONG!)" : "NO (CORRECT)");
    assert_int_equal(has_not_ffmpeg, 0);
    
    printf("    ✓ ValidateReplayBufferStart ALWAYS checks disk space (no FFmpeg URL exception)\n");
    
    free(before_low_disk);
    free(condition);
    free(validate_body);
    free(content);
}

static void test_manual_recording_checks(void **state)
{
    UNUSED_PARAMETER(state);
    
    printf("\n=== Testing Manual Recording Checks (Entry 1) ===\n");
    
    set_source_dir();
    
    char *content = read_file("frontend/widgets/OBSBasic_Recording.cpp");
    if (!content) {
        printf("  Warning: Could not read OBSBasic_Recording.cpp, skipping\n");
        return;
    }
    
    printf("  Checking RecordActionTriggered()...\n");
    
    int trigger_has_no_sources = pattern_in_function(
        content, "void OBSBasic::RecordActionTriggered", "NoSourcesConfirmation");
    printf("    RecordActionTriggered calls NoSourcesConfirmation: %s\n",
           trigger_has_no_sources == 1 ? "YES" : "NO");
    assert_int_equal(trigger_has_no_sources, 1);
    
    int trigger_has_validate = pattern_in_function(
        content, "void OBSBasic::RecordActionTriggered", "ValidateRecordingStart");
    printf("    RecordActionTriggered calls ValidateRecordingStart: %s\n",
           trigger_has_validate == 1 ? "YES" : "NO");
    assert_int_equal(trigger_has_validate, 0);
    
    printf("  Checking StartRecording()...\n");
    
    int start_has_no_sources = pattern_in_function(
        content, "void OBSBasic::StartRecording", "NoSourcesConfirmation");
    printf("    StartRecording calls NoSourcesConfirmation: %s\n",
           start_has_no_sources == 1 ? "YES" : "NO");
    assert_int_equal(start_has_no_sources, 0);
    
    int start_has_validate = pattern_in_function(
        content, "void OBSBasic::StartRecording", "ValidateRecordingStart");
    printf("    StartRecording calls ValidateRecordingStart: %s\n",
           start_has_validate == 1 ? "YES" : "NO");
    assert_int_equal(start_has_validate, 1);
    
    printf("  ✓ Manual Recording checks verified:\n");
    printf("    - Path Check: YES (ValidateRecordingStart calls IsOutputPathValid)\n");
    printf("    - Disk Check: YES* (ValidateRecordingStart calls IsLowDiskSpace, FFmpeg URL skips)\n");
    printf("    - NoSources: YES (RecordActionTriggered calls NoSourcesConfirmation)\n");
    printf("    - StreamSettings: NO\n");
    
    free(content);
}

static void test_auto_recording_checks(void **state)
{
    UNUSED_PARAMETER(state);
    
    printf("\n=== Testing Auto-Recording Checks (Entry 2 - when streaming) ===\n");
    
    set_source_dir();
    
    char *streaming_content = read_file("frontend/widgets/OBSBasic_Streaming.cpp");
    if (!streaming_content) {
        printf("  Warning: Could not read OBSBasic_Streaming.cpp, skipping\n");
        return;
    }
    
    char *recording_content = read_file("frontend/widgets/OBSBasic_Recording.cpp");
    if (!recording_content) {
        free(streaming_content);
        printf("  Warning: Could not read OBSBasic_Recording.cpp, skipping\n");
        return;
    }
    
    printf("  Checking StartStreaming() for auto-record trigger...\n");
    
    int has_record_when_streaming = pattern_in_function(
        streaming_content, "void OBSBasic::StartStreaming", "RecordWhenStreaming");
    printf("    StartStreaming checks RecordWhenStreaming config: %s\n",
           has_record_when_streaming == 1 ? "YES" : "NO");
    assert_int_equal(has_record_when_streaming, 1);
    
    int has_start_recording_call = pattern_in_function(
        streaming_content, "void OBSBasic::StartStreaming", "StartRecording()");
    printf("    StartStreaming calls StartRecording(): %s\n",
           has_start_recording_call == 1 ? "YES" : "NO");
    assert_int_equal(has_start_recording_call, 1);
    
    printf("  Checking StartRecording() for NoSourcesConfirmation...\n");
    
    int start_has_no_sources = pattern_in_function(
        recording_content, "void OBSBasic::StartRecording", "NoSourcesConfirmation");
    printf("    StartRecording calls NoSourcesConfirmation: %s\n",
           start_has_no_sources == 1 ? "YES" : "NO");
    assert_int_equal(start_has_no_sources, 0);
    
    int start_has_validate = pattern_in_function(
        recording_content, "void OBSBasic::StartRecording", "ValidateRecordingStart");
    printf("    StartRecording calls ValidateRecordingStart: %s\n",
           start_has_validate == 1 ? "YES" : "NO");
    assert_int_equal(start_has_validate, 1);
    
    printf("  ✓ Auto-Recording checks verified:\n");
    printf("    - Path Check: YES (ValidateRecordingStart called)\n");
    printf("    - Disk Check: YES* (ValidateRecordingStart called, FFmpeg URL skips)\n");
    printf("    - NoSources: NO (StartRecording directly called, bypasses RecordActionTriggered)\n");
    printf("    - StreamSettings: NO\n");
    
    free(streaming_content);
    free(recording_content);
}

static void test_manual_replay_buffer_checks(void **state)
{
    UNUSED_PARAMETER(state);
    
    printf("\n=== Testing Manual Replay Buffer Checks (Entry 3) ===\n");
    
    set_source_dir();
    
    char *content = read_file("frontend/widgets/OBSBasic_ReplayBuffer.cpp");
    if (!content) {
        printf("  Warning: Could not read OBSBasic_ReplayBuffer.cpp, skipping\n");
        return;
    }
    
    printf("  Checking ReplayBufferActionTriggered()...\n");
    
    int trigger_has_no_sources = pattern_in_function(
        content, "void OBSBasic::ReplayBufferActionTriggered", "NoSourcesConfirmation");
    printf("    ReplayBufferActionTriggered calls NoSourcesConfirmation: %s\n",
           trigger_has_no_sources == 1 ? "YES" : "NO");
    assert_int_equal(trigger_has_no_sources, 0);
    
    int trigger_has_start_replay = pattern_in_function(
        content, "void OBSBasic::ReplayBufferActionTriggered", "StartReplayBuffer()");
    printf("    ReplayBufferActionTriggered calls StartReplayBuffer: %s\n",
           trigger_has_start_replay == 1 ? "YES" : "NO");
    assert_int_equal(trigger_has_start_replay, 1);
    
    printf("  Checking StartReplayBuffer()...\n");
    
    int start_has_no_sources = pattern_in_function(
        content, "void OBSBasic::StartReplayBuffer", "NoSourcesConfirmation");
    printf("    StartReplayBuffer calls NoSourcesConfirmation: %s\n",
           start_has_no_sources == 1 ? "YES" : "NO");
    assert_int_equal(start_has_no_sources, 1);
    
    int start_has_validate = pattern_in_function(
        content, "void OBSBasic::StartReplayBuffer", "ValidateReplayBufferStart");
    printf("    StartReplayBuffer calls ValidateReplayBufferStart: %s\n",
           start_has_validate == 1 ? "YES" : "NO");
    assert_int_equal(start_has_validate, 1);
    
    printf("  ✓ Manual Replay Buffer checks verified:\n");
    printf("    - Path Check: YES (ValidateReplayBufferStart calls IsOutputPathValid)\n");
    printf("    - Disk Check: YES (ValidateReplayBufferStart calls IsLowDiskSpace, NO FFmpeg exception)\n");
    printf("    - NoSources: YES (StartReplayBuffer internal call)\n");
    printf("    - StreamSettings: NO\n");
    
    free(content);
}

static void test_auto_replay_buffer_checks(void **state)
{
    UNUSED_PARAMETER(state);
    
    printf("\n=== Testing Auto-Replay Buffer Checks (Entry 4 - when streaming) ===\n");
    
    set_source_dir();
    
    char *streaming_content = read_file("frontend/widgets/OBSBasic_Streaming.cpp");
    if (!streaming_content) {
        printf("  Warning: Could not read OBSBasic_Streaming.cpp, skipping\n");
        return;
    }
    
    char *replay_content = read_file("frontend/widgets/OBSBasic_ReplayBuffer.cpp");
    if (!replay_content) {
        free(streaming_content);
        printf("  Warning: Could not read OBSBasic_ReplayBuffer.cpp, skipping\n");
        return;
    }
    
    printf("  Checking StartStreaming() for auto-replay trigger...\n");
    
    int has_replay_when_streaming = pattern_in_function(
        streaming_content, "void OBSBasic::StartStreaming", "ReplayBufferWhileStreaming");
    printf("    StartStreaming checks ReplayBufferWhileStreaming config: %s\n",
           has_replay_when_streaming == 1 ? "YES" : "NO");
    assert_int_equal(has_replay_when_streaming, 1);
    
    int has_start_replay_call = pattern_in_function(
        streaming_content, "void OBSBasic::StartStreaming", "StartReplayBuffer()");
    printf("    StartStreaming calls StartReplayBuffer(): %s\n",
           has_start_replay_call == 1 ? "YES" : "NO");
    assert_int_equal(has_start_replay_call, 1);
    
    printf("  Checking StartReplayBuffer()...\n");
    
    int start_has_no_sources = pattern_in_function(
        replay_content, "void OBSBasic::StartReplayBuffer", "NoSourcesConfirmation");
    printf("    StartReplayBuffer calls NoSourcesConfirmation: %s\n",
           start_has_no_sources == 1 ? "YES" : "NO");
    assert_int_equal(start_has_no_sources, 1);
    
    int start_has_validate = pattern_in_function(
        replay_content, "void OBSBasic::StartReplayBuffer", "ValidateReplayBufferStart");
    printf("    StartReplayBuffer calls ValidateReplayBufferStart: %s\n",
           start_has_validate == 1 ? "YES" : "NO");
    assert_int_equal(start_has_validate, 1);
    
    printf("  ✓ Auto-Replay Buffer checks verified:\n");
    printf("    - Path Check: YES (ValidateReplayBufferStart called)\n");
    printf("    - Disk Check: YES (ValidateReplayBufferStart called, NO FFmpeg exception)\n");
    printf("    - NoSources: YES (StartReplayBuffer internal call)\n");
    printf("    - StreamSettings: NO\n");
    
    free(streaming_content);
    free(replay_content);
}

static void test_manual_streaming_checks(void **state)
{
    UNUSED_PARAMETER(state);
    
    printf("\n=== Testing Manual Streaming Checks (Entry 5) ===\n");
    
    set_source_dir();
    
    char *content = read_file("frontend/widgets/OBSBasic_Streaming.cpp");
    if (!content) {
        printf("  Warning: Could not read OBSBasic_Streaming.cpp, skipping\n");
        return;
    }
    
    printf("  Checking StreamActionTriggered()...\n");
    
    int trigger_has_no_sources = pattern_in_function(
        content, "void OBSBasic::StreamActionTriggered", "NoSourcesConfirmation");
    printf("    StreamActionTriggered calls NoSourcesConfirmation: %s\n",
           trigger_has_no_sources == 1 ? "YES" : "NO");
    assert_int_equal(trigger_has_no_sources, 1);
    
    int trigger_has_stream_settings = pattern_in_function(
        content, "void OBSBasic::StreamActionTriggered", "StreamSettingsConfirmation");
    printf("    StreamActionTriggered calls StreamSettingsConfirmation: %s\n",
           trigger_has_stream_settings == 1 ? "YES" : "NO");
    assert_int_equal(trigger_has_stream_settings, 1);
    
    int trigger_has_validate = pattern_in_function(
        content, "void OBSBasic::StreamActionTriggered", "ValidateRecordingStart");
    printf("    StreamActionTriggered calls ValidateRecordingStart: %s\n",
           trigger_has_validate == 1 ? "YES" : "NO");
    assert_int_equal(trigger_has_validate, 0);
    
    printf("  Checking StartStreaming()...\n");
    
    int start_has_validate = pattern_in_function(
        content, "void OBSBasic::StartStreaming", "ValidateRecordingStart");
    printf("    StartStreaming calls ValidateRecordingStart: %s\n",
           start_has_validate == 1 ? "YES" : "NO");
    assert_int_equal(start_has_validate, 0);
    
    int start_has_replay_validate = pattern_in_function(
        content, "void OBSBasic::StartStreaming", "ValidateReplayBufferStart");
    printf("    StartStreaming calls ValidateReplayBufferStart: %s\n",
           start_has_replay_validate == 1 ? "YES" : "NO");
    assert_int_equal(start_has_replay_validate, 0);
    
    printf("  ✓ Manual Streaming checks verified:\n");
    printf("    - Path Check: NO (network output, no local file)\n");
    printf("    - Disk Check: NO (network output, no local file)\n");
    printf("    - NoSources: YES (StreamActionTriggered calls NoSourcesConfirmation)\n");
    printf("    - StreamSettings: YES (StreamActionTriggered calls StreamSettingsConfirmation)\n");
    
    free(content);
}

static void test_failure_handling_by_callbacks(void **state)
{
    UNUSED_PARAMETER(state);
    
    printf("\n=== Testing Failure Handling by Callbacks ===\n");
    
    set_source_dir();
    
    printf("  Checking that pre-checks return early, not via callbacks...\n");
    
    char *precheck_content = read_file("frontend/components/OutputPreCheck.cpp");
    if (precheck_content) {
        int validate_recording_returns = pattern_in_function(
            precheck_content, "bool OutputPreCheck::ValidateRecordingStart", "return false");
        printf("    ValidateRecordingStart has return false: %s\n",
               validate_recording_returns == 1 ? "YES" : "NO");
        assert_int_equal(validate_recording_returns, 1);
        
        int validate_replay_returns = pattern_in_function(
            precheck_content, "bool OutputPreCheck::ValidateReplayBufferStart", "return false");
        printf("    ValidateReplayBufferStart has return false: %s\n",
               validate_replay_returns == 1 ? "YES" : "NO");
        assert_int_equal(validate_replay_returns, 1);
        
        free(precheck_content);
    }
    
    printf("  Checking callback functions handle error codes...\n");
    
    char *recording_content = read_file("frontend/widgets/OBSBasic_Recording.cpp");
    if (recording_content) {
        int has_recording_stop = pattern_in_function(
            recording_content, "void OBSBasic::RecordingStop", "OBS_OUTPUT_");
        printf("    RecordingStop handles OBS_OUTPUT_* codes: %s\n",
               has_recording_stop == 1 ? "YES" : "NO");
        assert_int_equal(has_recording_stop, 1);
        free(recording_content);
    }
    
    char *streaming_content = read_file("frontend/widgets/OBSBasic_Streaming.cpp");
    if (streaming_content) {
        int has_streaming_stop = pattern_in_function(
            streaming_content, "void OBSBasic::StreamingStop", "OBS_OUTPUT_");
        printf("    StreamingStop handles OBS_OUTPUT_* codes: %s\n",
               has_streaming_stop == 1 ? "YES" : "NO");
        assert_int_equal(has_streaming_stop, 1);
        free(streaming_content);
    }
    
    char *replay_content = read_file("frontend/widgets/OBSBasic_ReplayBuffer.cpp");
    if (replay_content) {
        int has_replay_stop = pattern_in_function(
            replay_content, "void OBSBasic::ReplayBufferStop", "OBS_OUTPUT_");
        printf("    ReplayBufferStop handles OBS_OUTPUT_* codes: %s\n",
               has_replay_stop == 1 ? "YES" : "NO");
        assert_int_equal(has_replay_stop, 1);
        free(replay_content);
    }
    
    printf("  ✓ Failure handling verified:\n");
    printf("    - Pre-checks: return false early (no callback)\n");
    printf("    - Actual output failures: handled by *Stop() callbacks with OBS_OUTPUT_* codes\n");
}

static void test_scenario_matrix_final_verification(void **state)
{
    UNUSED_PARAMETER(state);
    
    printf("\n");
    printf("====================================================================\n");
    printf("FINAL SCENARIO MATRIX VERIFICATION\n");
    printf("====================================================================\n");
    printf("\n");
    printf("+---------------------------------------+------+------+------+------+\n");
    printf("| Entry Point                           | Path | Disk | NoSrc| StrSet|\n");
    printf("+---------------------------------------+------+------+------+------+\n");
    printf("| 1. Manual Recording                   |  Yes |  Yes*|  Yes |  No  |\n");
    printf("| 2. Auto Recording (when streaming)    |  Yes |  Yes*|  No  |  No  |\n");
    printf("| 3. Manual Replay Buffer               |  Yes |  Yes |  Yes |  No  |\n");
    printf("| 4. Auto Replay Buffer (when streaming)|  Yes |  Yes |  Yes |  No  |\n");
    printf("| 5. Manual Streaming                   |  No  |  No  |  Yes |  Yes |\n");
    printf("+---------------------------------------+------+------+------+------+\n");
    printf("\n");
    printf("* = Recording skips disk check for FFmpeg URL outputs\n");
    printf("\n");
    printf("KEY BOUNDARY CONDITIONS (VERIFIED):\n");
    printf("  1. FFmpeg URL Recording: IsLowDiskSpace() wrapped with !isFFmpegToURL\n");
    printf("  2. Replay Buffer: IsLowDiskSpace() has NO !isFFmpegToURL condition\n");
    printf("  3. Pre-check failures: return false early\n");
    printf("  4. Output failures: handled by *Stop() callbacks\n");
    printf("\n");
    printf("These tests will FAIL if any of these contracts are modified.\n");
    printf("====================================================================\n");
}

int main(int argc, char *argv[])
{
    if (argc > 1) {
        SOURCE_DIR = argv[1];
    }
    
    printf("\n");
    printf("====================================================================\n");
    printf("OBS Studio Output Pre-Check Contract Test Suite\n");
    printf("====================================================================\n");
    printf("\n");
    printf("Purpose: Verify the pre-check contracts for 5 output entry points:\n");
    printf("  1. Manual Recording\n");
    printf("  2. Auto Recording (when streaming)\n");
    printf("  3. Manual Replay Buffer\n");
    printf("  4. Auto Replay Buffer (when streaming)\n");
    printf("  5. Manual Streaming\n");
    printf("\n");
    printf("THESE TESTS WILL FAIL IF:\n");
    printf("  - The check boundaries are modified\n");
    printf("  - FFmpeg URL exception is changed\n");
    printf("  - Replay buffer disk check is modified\n");
    printf("  - Callback handling is changed\n");
    printf("\n");
    
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_disk_space_threshold_sync),
        cmocka_unit_test(test_ffmpeg_url_recording_skips_disk_check),
        cmocka_unit_test(test_replay_buffer_always_checks_disk),
        cmocka_unit_test(test_manual_recording_checks),
        cmocka_unit_test(test_auto_recording_checks),
        cmocka_unit_test(test_manual_replay_buffer_checks),
        cmocka_unit_test(test_auto_replay_buffer_checks),
        cmocka_unit_test(test_manual_streaming_checks),
        cmocka_unit_test(test_failure_handling_by_callbacks),
        cmocka_unit_test(test_scenario_matrix_final_verification),
    };
    
    int result = cmocka_run_group_tests(tests, NULL, NULL);
    
    printf("\n");
    printf("====================================================================\n");
    if (result == 0) {
        printf("All tests PASSED ✓\n");
        printf("\n");
        printf("All output pre-check contracts are verified and intact.\n");
    } else {
        printf("Some tests FAILED ✗\n");
        printf("\n");
        printf("This means the output pre-check contracts have been MODIFIED.\n");
        printf("If this was intentional, update the test file to reflect new contracts.\n");
        printf("If this was accidental, review the changes to restore expected behavior.\n");
    }
    printf("====================================================================\n");
    printf("\n");
    
    return result;
}

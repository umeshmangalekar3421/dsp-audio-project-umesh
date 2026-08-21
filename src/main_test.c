#include <stdio.h>
#include <stdlib.h>

#include "config_loader.h"
#include "audio_config.h"
#include "pipeline.h"

int main(void)
{
    printf("=== AUDIO DSP PIPELINE RUNTIME ===\n\n");

    /* Step 1: Load and decrypt configuration */
    audio_config_t config = {0};
    if (load_config(&config) != 0)
    {
        printf("[ERROR] Configuration loading failed!\n");
        return EXIT_FAILURE;
    }

    /* Step 2: Initialize & Execute Pipeline */
    pipeline_hdl_t pipeline_instance = {0};
    pipeline_hdl_t *pPipeline = &pipeline_instance;

    pPipeline->enable_eq      = (uint8_t)config.enable_eq;
    pPipeline->enable_delay   = (uint8_t)config.enable_delay;
    pPipeline->enable_limiter = (uint8_t)config.enable_limiter;

    pipeline_init_status_t init_statuses = {0};
    uint32_t expected_pipeline_size = 0;

    if (pipeline_open(&expected_pipeline_size) != STATUS_OK ||
        pipeline_init(pPipeline, &init_statuses) != STATUS_OK)
    {
        printf("[ERROR] DSP pipeline initialization failed!\n");
        return EXIT_FAILURE;
    }

    printf("Processing audio pipeline...\n");
    if (pipeline_run_file(pPipeline) == STATUS_OK)
    {
        printf("\n=== DSP PIPELINE RUN COMPLETED SUCCESSFULLY ===\n\n");
    }

    pipeline_close(pPipeline);

    /* ============================================================
     * CMAKE WINMERGE TIMELINE TRIGGER
     * ============================================================ */
#ifdef ENABLE_WINMERGE_TIMELINE
    printf("--------------------------------------------------\n");
    printf("Launching Git Timeline & WinMerge GUI Tool...\n");
    printf("--------------------------------------------------\n");
    
    /* Launches Python Git Timeline script */
    system("python D:\\dsp-audio-project\\git_timeline_gui.py");
#endif

    return EXIT_SUCCESS;
}
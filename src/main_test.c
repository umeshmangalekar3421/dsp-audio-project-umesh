#include <stdio.h>
#include <stdlib.h>
#include "pipeline.h"

int main() 
{
    pipeline_hdl_t pipeline_instance;
    pipeline_hdl_t *pPipeline = &pipeline_instance;

    pPipeline->enable_bypass  = 0;  
    pPipeline->enable_mute    = 0;  
    pPipeline->enable_eq      = 1;  
    pPipeline->enable_delay   = 1;  
    pPipeline->enable_limiter = 1;  
    pPipeline->enable_gain    = 0;  

    pipeline_init_status_t init_statuses = {0};
    uint32_t expected_pipeline_size = 0;

    printf("=== RUNNING AUDIO PIPELINE ===\n\n");

    // 1. PIPELINE OPEN
    if (pipeline_open(&expected_pipeline_size) != STATUS_OK) 
    {
        printf(" Pipeline verification failed.\n");
        return 1;
    }

    // 2. PIPELINE INIT
    STATUS overall_status = pipeline_init(pPipeline, &init_statuses);

    printf("\n=== Module Initialization Status ===\n");
    printf("Low Pass   : %s\n", (init_statuses.st_lp == STATUS_OK) ? "SUCCESS" : "FAILED");
    printf("Band Pass  : %s\n", (init_statuses.st_bp == STATUS_OK) ? "SUCCESS" : "FAILED");
    printf("High Pass  : %s\n", (init_statuses.st_hp == STATUS_OK) ? "SUCCESS" : "FAILED");
    printf("Gain       : %s\n", (init_statuses.st_gn == STATUS_OK) ? "SUCCESS" : "FAILED");
    printf("Delay      : %s\n", (init_statuses.st_dl == STATUS_OK) ? "SUCCESS" : "FAILED");
    printf("Limiter    : %s\n", (init_statuses.st_lm == STATUS_OK) ? "SUCCESS" : "FAILED");
    printf("====================================\n\n");

    if (overall_status != STATUS_OK) 
    {
        printf("Pipeline verification check failed.\n");
        return 1;
    }

    // 3. PIPELINE PROCESS 
    printf(" Calling pipeline_run_file to audio blocks...\n");
    if (pipeline_run_file(pPipeline) == STATUS_OK) 
    {
        printf(" pipeline_run_file processing completed successfully!\n");
    } 
    else 
    {
        printf(" error encountered during process loop.\n");
    }

    // 4. PIPELINE CLOSE
    pipeline_close(pPipeline);

    printf("=== RUN COMPLETED CLEANLY ===\n");
    return 0;
}
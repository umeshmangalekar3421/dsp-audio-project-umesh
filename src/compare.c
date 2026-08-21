#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void do_compare_output(void) 
{
    printf("\n=== [1/2] RUNNING DSP ENGINE ===\n");
    
    int result = system("C:\\dsp-audio-project\\out\\build\\Debug\\dsp_test.exe");
    if (result != 0) 
    {
        result = system("C:\\dsp-audio-project\\out\\build\\x64-Debug\\dsp_test.exe");
    }

    if (result != 0) 
    {
        printf("\n[ERROR] Engine failed or dsp_test.exe could not be found!\n");
        system("pause");
        return;
    }

    printf("\n=== [2/2] OPENING WINMERGE FOR AUDIO COMPARISON ===\n");
    system("\"\"C:\\Users\\Umesh\\AppData\\Local\\Programs\\WinMerge\\WinMergeU.exe\" "
           "\"C:\\dsp-audio-project\\tests\\final_test1.wav\" "
           "\"C:\\Users\\Umesh\\Downloads\\final_test1.wav\"\"");
    
    system("pause");
}

void do_compare_code(void) 
{
    printf("\n=== CHECKING MODIFIED FILES IN GIT ===\n");
    // Show summary of changed files directly in the console
    system("git -C \"C:\\dsp-audio-project\" status --short");

    printf("\n=== OPENING WINMERGE FOLDER COMPARISON ===\n");
    // '-d' flag opens all changed files (.c, .h, .txt) in a single WinMerge folder list
    system("git -C \"C:\\dsp-audio-project\" difftool -d -y");

    printf("\n--------------------------------------------------\n");
    printf("If WinMerge did not open, all project files are unchanged!\n");
    printf("(Make an edit in any file and save it to test the comparison)\n");
    system("pause");
}

int main(int argc, char *argv[]) 
{
#if defined(MODE_OUTPUT)
    do_compare_output();
    return 0;

#elif defined(MODE_CODE)
    do_compare_code();
    return 0;

#else
    if (argc > 1) 
    {
        if (strcmp(argv[1], "output") == 0) 
        {
            do_compare_output();
            return 0;
        } 
        else if (strcmp(argv[1], "code") == 0) 
        {
            do_compare_code();
            return 0;
        }
    }

    int choice = 0;
    printf("========================================\n");
    printf("       DSP AUDIO COMPARISON TOOL        \n");
    printf("========================================\n");
    printf("1. Compare Audio Output (Golden vs New)\n");
    printf("2. Compare Source Code (Folder Diff List)\n");
    printf("3. Exit\n");
    printf("----------------------------------------\n");
    printf("Select option (1-3): ");

    if (scanf("%d", &choice) != 1) return 1;

    switch (choice) 
    {
        case 1: do_compare_output(); break;
        case 2: do_compare_code(); break;
        default: break;
    }
    return 0;
#endif
}
#include "header.h"

char* external_commands[155];
extern char prompt[25];
extern char input_string[100];
extern struct stop arr[50];
extern int stop_count;
int pid;
int status;

void scan_input(char *prompt, char *input_string)
{
        signal(SIGINT,signal_handler); // print prompt only on ctrl + c
        signal(SIGTSTP,signal_handler); // print prompt only on ctrl + z

        extract_external_commands(external_commands);

        extern int external_commands_count;

        while(1)
        {
                printf("%s",prompt);
                printf("$ ");

                input_string[0] = '\0'; // clearing buffer first
                scanf("%[^\n]",input_string);
                getchar(); // Clearing the buffer

                if(strncmp(input_string,"PS1=",4) == 0)
                {
                        if(input_string[4] != ' ')
                        {
                                strcpy(prompt,input_string+4);
				continue;
                        }
                        else
                        {
                                printf("command not found\n");
				continue;
                        }
                }
		char* command = get_command(input_string);

                if(command == NULL )
                {
			perror("[ERROR] < get_command > founded ' ' at beginning");
                }

                int type = check_command_type(command);

                switch(type)
                {
			case BUILTIN:
                        {
				execute_internal_commands(input_string);
                                break;
                        }
                        case EXTERNAL:
                        {
		  		pid = fork();
				if(pid == 0)
				{
					signal(SIGINT,SIG_DFL);
					signal(SIGTSTP,SIG_DFL);
			
					execute_external_command(input_string);
					exit(1);
				}
				else
				{
					waitpid(pid, &status, WUNTRACED);
					pid = 0;
				}
				break;
			}
			case NO_COMMAND:
			{
				break;
			}
		}
	}
}

void signal_handler(int num) 
{
	if (num == SIGINT) // Ctrl+C
	{
		if (pid == 0)
		{
			printf("\n%s", prompt); // Print prompt again
			fflush(stdout);
		}
	}
	else if (num == SIGTSTP) // Ctrl+Z
	{
		if (pid == 0)
		{
			printf("\n%s", prompt); // Print prompt again
			fflush(stdout);
		}
		else
		{
			arr[stop_count].spid = pid;  // Store process id
			strcpy(arr[stop_count].name, input_string); // Store process name
			kill(pid, SIGTSTP);  // Send stop signal to process
			stop_count++;  // Increment stop count
		}
	}
	else if ((num) == SIGCHLD) // Child process status change
	{
		waitpid(-1, &status, WNOHANG); // Non-blocking wait for child process
	}

	return;
}

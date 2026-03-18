#include "header.h"

char *builtins[] = {"echo", "printf", "read", "cd", "pwd", "pushd", "popd", "dirs", "let", "eval",
					"set", "unset", "export", "declare", "typeset", "readonly", "getopts", "source", "exit", "exec", "shopt", "caller", "true", "type", "hash", "bind", "help", "jobs", "fg", "bg", NULL};

char command[20]; // To store the command
extern char *external_commands[155]; // Increased size to 154
extern int status;  // To store the status of last executed command
struct stop arr[50];  // To store stopped processes
int stop_count = 0;  // Count of stopped processes

char *get_command(char *input_string)
{

	int i = 0;  // Index for input string
	
	while (input_string[i] != ' ' && input_string[i] != '\0') // Loop until space or end of string
	{
		command[i] = input_string[i]; // Copy character to command
		i++; 
	}
	command[i] = '\0'; // Null terminate the command
	return command;
}

int check_command_type(char *command) 
{
	for (int i = 0; builtins[i]; i++) // Loop through built-in commands
	{
		if (strcmp(command, builtins[i]) == 0) // Compare command with built-in command
		{
			return BUILTIN; // Return BUILTIN if found
		}
	}
	for (int i = 0; external_commands[i]; i++) // Loop through external commands
	{
		if (strcmp(command, external_commands[i]) == 0) // Compare command with external command
		{
			return EXTERNAL; // Return EXTERNAL if found
		}
	}
	return NO_COMMAND;
}

void extract_external_commands(char **external_commands) 
{
	int fd = open("ext_commands.txt", O_RDONLY, 0666); // Open the file
	if (fd < 0)									
	{
		perror("Failed to open ext_commands.txt"); // Print error message
		exit(1); // Exit the program
	}

	char arr[50]; // To store each command
	char ch;  // To read each character
	int i = 0;
	int idx = 0;

	while ((read(fd, &ch, 1)) > 0) // Read each character
	{
		if (ch == '\n')
		{
			arr[i] = '\0';
			external_commands[idx] = malloc(strlen(arr) + 1); // Allocate memory for command

			strcpy(external_commands[idx], arr); // Copy command to array
			idx++;

			i = 0;
		}
		else
		{
			arr[i++] = ch; // Store character in array
		}
	}
	external_commands[idx] = NULL; // Null terminate the array
	close(fd);  // Close the file
}

void execute_external_command(char *input_string)
{
    int len = strlen(input_string);

    // Remove trailing spaces
    while (len > 0 && input_string[len - 1] == ' ')
    {
        input_string[len - 1] = '\0';
        len--;
    }

    int c = 0;

    // To count number of arguments
    for (int i = 0; input_string[i] != '\0'; i++)
    {
        if (input_string[i] == ' ' || input_string[i + 1] == '\0')
            c++;
    }

    // TO allocate argv
    char **argv = malloc((c + 1) * sizeof(char *));
    int argc = 0;
    char temp[50];

    // Converting 1D to 2D argv
    int i = 0, j = 0;
    while (1)
    {
        if (input_string[i] == ' ' || input_string[i] == '\0')
        {
            if (j > 0)
            {
                temp[j] = '\0';
                argv[argc] = malloc(strlen(temp) + 1);
                strcpy(argv[argc], temp);
                argc++;
                j = 0;

                if (input_string[i] == '\0')
                    break;
            }
        }
        else
        {
            temp[j++] = input_string[i];
        }
        i++;
    }
    argv[argc] = NULL;

    // Checking if pipe exists or not
    int pipe_present = 0;
    for (int i = 0; i < argc; i++)
    {
        if (strcmp(argv[i], "|") == 0)
        {
            pipe_present = 1;
            break;
        }
    }

    if (pipe_present == 0)
    {
        execvp(argv[0], argv);
        perror("execvp");
	exit(1);
    }

    // Pipe handling
    else
    {
        int arr[argc];
        int pipe_count = 0;
        int idx = 0;

        arr[idx++] = 0;

        for (int i = 0; i < argc; i++)
        {
            if (strcmp(argv[i], "|") == 0)
            {
                argv[i] = NULL;
                arr[idx++] = i + 1;
                pipe_count++;
            }
        }

        int prev_fd = -1;
        int fd[2];

        for (int i = 0; i <= pipe_count; i++)
        {
            if (i != pipe_count)
                pipe(fd);

            pid_t pid = fork();

            if (pid == 0)
            {
                if (prev_fd != -1)
                {
                    dup2(prev_fd, 0);
                    close(prev_fd);
                }

                if (i != pipe_count)
                {
                    dup2(fd[1], 1);
                    close(fd[0]);
                    close(fd[1]);
                }

                execvp(argv[arr[i]], argv + arr[i]);
                perror("execvp");
                exit(1);
            }

            if (prev_fd != -1)
	    {
                close(prev_fd);
	    }

            if (i != pipe_count)
            {
                close(fd[1]);
                prev_fd = fd[0];
            }
        }

        for (int i = 0; i <= pipe_count; i++)
	{
	    	wait(NULL);
	}
    }
}

void execute_internal_commands(char *input_string)
{
    if (strcmp(input_string, "exit") == 0)  // exit command
    {
        exit(0);
    }
    else if (strcmp(input_string, "pwd") == 0)  // pwd command
    {
        char buff[50];

        getcwd(buff, 50);
        printf("%s\n", buff);
    }
    else if (strncmp(input_string, "cd", 2) == 0)  // cd command
    {
        char *token = strtok(input_string, " ");
        token = strtok(NULL, " ");

        if (token != NULL)
	{
            chdir(token);
	}
    }
    else if (strcmp(input_string, "echo $$") == 0)  // echo $$ : print shell PID
    {
        printf("%d\n", getpid());
    }
    else if (strcmp(input_string, "echo $?") == 0)  // echo $? : print last command exit status
    {
        if (WIFEXITED(status))
	{
            printf("%d\n", WEXITSTATUS(status));
	}
    }
    else if (strcmp(input_string, "echo $SHELL") == 0)  // echo $SHELL
    {
        printf("%s\n", getenv("SHELL"));
    }
    else if (strcmp(input_string, "jobs") == 0)  // jobs command
    {
        for (int i = 0; i < stop_count; i++)
        {
            printf("[%d] Stopped\t %s [%d]\n", i + 1, arr[i].name, arr[i].spid);
        }
    }
    else if (strcmp(input_string, "fg") == 0)  // fg command
    {
        if (stop_count > 0)
        {
            kill(arr[stop_count - 1].spid, SIGCONT);
            waitpid(arr[stop_count - 1].spid, &status, WUNTRACED);
            stop_count--;
        }
    }
    else if (strcmp(input_string, "bg") == 0) // bg command
    {
        if (stop_count > 0)
        {
            signal(SIGCHLD, signal_handler);
            kill(arr[stop_count - 1].spid, SIGCONT);
            stop_count--;
        }
    }
}


#include <stdlib.h>
#include <string.h>
#include <stdio.h>


enum state_t
{
    out_e,
    name_parsed_e,
    in_name_e,
    value_parsed_e,
    in_value_e
};

struct configValue
{
    char * name;
    char * value;
};

struct tabConfigValue
{
    struct configValue * tab;
    int size;
    int alloc;
};

void addToTab(struct tabConfigValue *tab, struct configValue value)
{
    if (tab->size == tab->alloc)
    {
        tab->alloc = tab->alloc * 2;
        tab->tab = (struct configValue *) realloc((void*)tab->tab, tab->alloc * sizeof(struct configValue));
    }
    memcpy(&(tab->tab[tab->size]), &value, sizeof(struct configValue));
    tab->size = tab->size + 1;
}

struct configValue * getValue(const char * name, struct tabConfigValue *tab)
{
    int i;
    for (i=0; i<tab->size; ++i)
    {
        if (strcmp(name, tab->tab[i].name)==0)
        {
            return &tab->tab[i];
        }
    }
    printf("Error : %s is not a valid name\n", name);
    exit(1);
}

int myGetline(char ** buffer, size_t * size, FILE * stream)
{
    ssize_t result = getline(buffer, size, stream);
    if (result > 0)
    {
        if ((*buffer)[result-1] == '\n')
        {
            (*buffer)[result-1] = 0;
            return (int)(result - 1);
        }
    }
    return (int)result;
}

int main(int argc, char ** argv)
{
    if (argc != 4)
    {
        printf("Usage : %s <masterconfig file> <config file> <Makefile.conf>\n", argv[0]);
        return 1;
    }
    // first we parse the config file
    FILE * afile = fopen(argv[2], "r");

    size_t size = 200;
    char * buffer = (char*) malloc(size);

    struct tabConfigValue aTab;
    aTab.size = 0;
    aTab.alloc = 10;
    aTab.tab = (struct configValue *) malloc(aTab.alloc * sizeof (struct configValue));

    while (myGetline(&buffer, &size, afile) >= 0)
    {
        if (buffer[0] == 0 || buffer[0] == '#')
        {
            continue;
        }
        // search the = caracter
        int i;
        for (i=0; buffer[i] != 0; ++i)
        {
            if (buffer[i] == '=') break;
        }
        if (buffer[i] == 0)
        {
            printf("Error at that line in %s : %s\n", argv[2], buffer);
            return 1;
        }
        //replace the = by \0
        buffer[i] = 0;
        struct configValue aValue;
        aValue.name = strdup(buffer);
        aValue.value = strdup(&buffer[i+1]);
        addToTab(&aTab, aValue);
    }

    fclose(afile);

    // then we parse the master config file
    // When we find something to generate, we generate it
    FILE * aMasterFile = fopen(argv[1], "r");
    FILE * aMakeFile = fopen(argv[3], "w");

    struct configValue * aCurrentValue = NULL;
    int state = out_e;
    int lineNo = 0;
    int generate = 0;
    while (myGetline(&buffer, &size, aMasterFile) >= 0)
    {
        ++lineNo;
        if (state != in_value_e && (buffer[0] == 0 || buffer[0] == '#'))
        {
            continue;
        }
        switch (state)
        {
        case out_e:
            aCurrentValue = getValue(buffer, &aTab);
            state = name_parsed_e;
            break;
        case name_parsed_e:
            if (strcmp(buffer, "{")==0)
            {
                state = in_name_e;
            }
            else
            {
                printf("Error at line %d in file %s ( \"{\" expected)\n", lineNo, argv[1]);
                return 1;
            }
            break;
        case in_name_e:
            if (strcmp(buffer, "}")==0)
            {
                state = out_e;
            }
            else if (strcmp(buffer, aCurrentValue->value) == 0)
            {
                generate = 1;
                state = value_parsed_e;
            }
            else
            {
                generate = 0;
                state = value_parsed_e;
            }
            break;
        case value_parsed_e:
            if (strcmp(buffer, "{")==0)
            {
                state = in_value_e;
            }
            else
            {
                printf("Error at line %d in file %s ( \"{\" expected)\n", lineNo, argv[1]);
                return 1;
            }
            break;
        case in_value_e:
            if (strcmp(buffer, "}")==0)
            {
                state = in_name_e;
            }
            else
            {
                if (generate == 1)
                {
                    fprintf(aMakeFile, "%s\n", buffer);
                }
            }
            break;
        }
    }
    fclose (aMakeFile);
    fclose (aMasterFile);
    return 0;
}

#include <stdio.h>
#include <stdlib.h>

#define MAX_EVENTS 200

typedef struct 
{
    int h;
    int m;
    int vm;
    double cpu;
    double ram;
} 
Event;

// Объявления функций
int readEvent(FILE *file, Event *event);
int isDuplicate(Event a, Event b);
int filterDuplicates(Event buffer[], int count,
                     Event archiveBuffer[], int *duplicates);
int getElapsedMinutes(Event first, Event last);
int shouldArchive(int count, int maxEvents, int elapsedMinutes);
int writeArchive(FILE *file, Event events[], int count);
int processBuffer(FILE *file, Event buffer[], int *count,
                  int *duplicatesRemoved, int *archivedRecords);

int main()
{
    FILE *inputFile;
    FILE *archiveFile;

    Event buffer[MAX_EVENTS];
    Event event;

    int count = 0;
    int received = 0;
    int duplicatesRemoved = 0;
    int archivedRecords = 0;

    int result;
    int elapsedMinutes;

    inputFile = fopen("input.txt", "r");

    if (inputFile == NULL) 
    {
        printf("Ошибка открытия input.txt\n");
        return 1;
    }

    archiveFile = fopen("archive.txt", "w");

    if (archiveFile == NULL) 
    {
        printf("Ошибка создания archive.txt\n");
        fclose(inputFile);
        return 1;
    }

    while ((result = readEvent(inputFile, &event)) != 0) 
    {

        if (result == -1) 
        {
            printf("Некорректная запись пропущена.\n");
            continue;
        }

        received++;

        if (count >= MAX_EVENTS) 
        {
            if (!processBuffer(archiveFile, buffer, &count, &duplicatesRemoved, &archivedRecords)) 
                               {
                printf("Ошибка записи архива.\n");
                fclose(inputFile);
                fclose(archiveFile);
                return 1;
            }
        }

        buffer[count] = event;
        count++;

        elapsedMinutes = getElapsedMinutes(buffer[0], event);

        if (shouldArchive(count, MAX_EVENTS, elapsedMinutes)) 
        {
            if (!processBuffer(archiveFile, buffer, &count, &duplicatesRemoved, &archivedRecords)) 
                               {
                printf("Ошибка записи архива.\n");
                fclose(inputFile);
                fclose(archiveFile);
                return 1;
            }
        }
    }

    // Архивация оставшихся записей
    if (count > 0) 
    {
        if (!processBuffer(archiveFile, buffer, &count, &duplicatesRemoved, &archivedRecords))
                           {
            printf("Ошибка записи архива.\n");
            fclose(inputFile);
            fclose(archiveFile);
            return 1;
        }
    }

    printf("\nРезультаты работы программы:\n");
    printf("Получено записей: %d\n", received);
    printf("Удалено дубликатов: %d\n", duplicatesRemoved);
    printf("Записано в архив: %d\n", archivedRecords);

    fclose(inputFile);
    fclose(archiveFile);

    return 0;
}

// Чтение и проверка сообщения
int readEvent(FILE *file, Event *event)
{
    char line[256];
    char extra;

    if (fgets(line, sizeof(line), file) == NULL) 
    {
        return 0;
    }

    if (sscanf(line, "%d:%d %d %lf %lf %c", &event->h, &event->m, &event->vm, &event->cpu, &event->ram, &extra) != 5) 
               {
        return -1;
    }

    if (event->h < 0 || event->h > 23 || event->m < 0 || event->m > 59 || event->vm < 1 || event->cpu < 0 || event->cpu > 100 || event->ram < 0 || event->ram > 100)
    {
        return -1;
    }

    return 1;
}

// Проверка двух записей на дубликат
int isDuplicate(Event a, Event b)
{
    if (a.vm == b.vm && a.cpu == b.cpu && a.ram == b.ram)
    {
        return 1;
    }

    return 0;
}

// Удаление дубликатов
int filterDuplicates(Event buffer[], int count, Event archiveBuffer[], int *duplicates)
{
    int i, j;
    int archiveCount = 0;

    *duplicates = 0;

    for (i = 0; i < count; i++) 
    {

        int found = 0;

        for (j = 0; j < archiveCount; j++) 
        {
            if (isDuplicate(buffer[i], archiveBuffer[j])) 
            {
                found = 1;
                break;
            }
        }

        if (found == 0) 
        {
            archiveBuffer[archiveCount] = buffer[i];
            archiveCount++;
        }
        else 
        {
            (*duplicates)++;
        }
    }

    return archiveCount;
}

// Вычисление разницы между временем событий
int getElapsedMinutes(Event first, Event last)
{
    int firstTime;
    int lastTime;
    int difference;

    firstTime = first.h * 60 + first.m;
    lastTime = last.h * 60 + last.m;

    difference = lastTime - firstTime;

    if (difference < 0) 
    {
        difference += 24 * 60;
    }

    return difference;
}

// Проверка регламента архивации
int shouldArchive(int count, int maxEvents, int elapsedMinutes)
{
    int condition1;
    int condition2;
    int condition3;

    condition1 = (elapsedMinutes >= 30);
    condition2 = (count >= 100);
    condition3 = (count >= maxEvents * 70 / 100);

    if (condition1 + condition2 + condition3 >= 2) 
    {
        return 1;
    }

    return 0;
}

// Запись событий в архивный файл
int writeArchive(FILE *file, Event events[], int count)
{
    int i;

    for (i = 0; i < count; i++) 
    {
        if (fprintf(file, "%02d:%02d %02d %g %g\n", events[i].h, events[i].m, events[i].vm, events[i].cpu, events[i].ram) < 0)
        {
            return 0;
        }
    }

    return 1;
}

// Полная обработка буфера
int processBuffer(FILE *file, Event buffer[], int *count, int *duplicatesRemoved, int *archivedRecords)
{
    Event archiveBuffer[MAX_EVENTS];

    int duplicates;
    int archiveCount;

    if (*count == 0) 
    {
        return 1;
    }

    archiveCount = filterDuplicates(buffer, *count, archiveBuffer, &duplicates);

    if (!writeArchive(file, archiveBuffer, archiveCount)) 
    {
        return 0;
    }

    *duplicatesRemoved += duplicates;
    *archivedRecords += archiveCount;

    *count = 0;

    return 1;
}

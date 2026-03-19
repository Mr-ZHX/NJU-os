#include "lib.h"
#include "types.h"


#define BUFFER_SIZE 1
#define PRODUCER_NUM 4

// 信号量定义
sem_t mutex;        // 互斥信号量，初始值为1
sem_t sizeremain;        // 空缓冲区信号量，初始值为BUFFER_SIZE
sem_t product;         // 满缓冲区信号量，初始值为0

// sharedvar_t buffer[BUFFER_SIZE];
// sharedvar_t in;         // 生产者放入位置
// sharedvar_t out;        // 消费者取出位置

void producer(int id) {
    while(1) {
        // 生产数据
        printf("Producer %d: wait for produce\n", id);
        sleep(128);
        
        // 等待空缓冲区
        sem_wait(&sizeremain);
        sleep(128);
        
        // 进入临界区
        sem_wait(&mutex);
        sleep(128);

		printf("Producer %d: produce\n", id);
        sleep(128);
        
        // 离开临界区
        sem_post(&mutex);
        sleep(128);
        
        // 增加满缓冲区计数
        sem_post(&product);
		
        sleep(128);
    }
}

void consumer() {
    while(1) {
        // 等待满缓冲区

		printf("Consumer waiting for consuming\n");
        sem_wait(&product);
        sleep(128);
        
        // 进入临界区
        sem_wait(&mutex);
        sleep(128);
        
    
		printf("Consumer : consume\n");
        sleep(128);
        
        // 离开临界区
        sem_post(&mutex);
        sleep(128);
        
        // 增加空缓冲区计数
        sem_post(&sizeremain);
        sleep(128);
    }
}

sem_t WriteMutex;
sem_t CountMutex;
sharedvar_t Rcount;
sharedvar_t mod;



void reader()
{
	sem_wait(&CountMutex);
	if (Rcount == 0)
  	{
		sem_wait(&WriteMutex);
	}
++Rcount;

// writeSharedVariable(&Rcount,readSharedVariable(&Rcount)+1);
// printf("Rcount=%d\n",Rcount);
//printf("rc=%d\n",rc);
	sem_post(&CountMutex);
	printf("reading\n");
	int number=readSharedVariable(&mod);
	printf("mod=%d\n",mod);
	//sleep(128);
	printf("number in reader=%d\n",number);
	sem_wait(&CountMutex);
--Rcount;

// writeSharedVariable(&Rcount,readSharedVariable(&Rcount)-1);
// printf("Rcount=%d\n",Rcount);
//printf("rc=%d\n",rc);
	if (Rcount == 0)
  	{
		sem_post(&WriteMutex);
	}
	sem_post(&CountMutex);
}

void writer()
{
	sem_wait(&WriteMutex);
	sleep(128);
printf("writing\n");
//printf("val=%d\n",readSharedVariable(&mod));
writeSharedVariable(&mod,readSharedVariable(&mod)+1);


printf("number modified in writer=%d\n",readSharedVariable(&mod));
sleep(128);
	sem_post(&WriteMutex);
}

sem_t QueueMutex;

void readerfair()
{
    sem_wait(&QueueMutex);
    sleep(128);
   sem_wait(&CountMutex);
   printf("11111111111\n");
	if (Rcount == 0)
  	{
		sem_wait(&WriteMutex);
	}
//++Rcount;

writeSharedVariable(&Rcount,readSharedVariable(&Rcount)+1);
printf("Rcount=%d\n",Rcount);
//printf("rc=%d\n",rc);
sem_post(&QueueMutex);
	sem_post(&CountMutex);
	printf("reading\n");
	int number=readSharedVariable(&mod);
	printf("mod=%d\n",mod);
	//sleep(128);
	printf("number in reader=%d\n",number);
	sem_wait(&CountMutex);
//--Rcount;

writeSharedVariable(&Rcount,readSharedVariable(&Rcount)-1);
printf("Rcount=%d\n",Rcount);
//printf("rc=%d\n",rc);
	if (Rcount == 0)
  	{
		sem_post(&WriteMutex);
	}
	sem_post(&CountMutex);
}

void writerfair()
{
    sem_wait(&QueueMutex);
	sleep(128);
	printf("222222\n");
	sem_wait(&WriteMutex);
	sleep(128);
	sem_post(&QueueMutex);
printf("writing\n");
//printf("val=%d\n",readSharedVariable(&mod));
writeSharedVariable(&mod,readSharedVariable(&mod)+1);


printf("number modified in writer=%d\n",readSharedVariable(&mod));
sleep(128);
	sem_post(&WriteMutex);
}

int uEntry(void)
{
	// For lab4.1
	// Test 'scanf'
	int dec = 0;
	int hex = 0;
	char str[6];
	char cha = 0;
	int ret = 0;
	while (1) {
		printf("Input:\" Test %%c Test %%6s %%d %%x\"\n");
		ret = scanf(" Test %c Test %6s %d %x", &cha, str, &dec, &hex);
		//ret = scanf(" test %c test %6s %d %x", &cha, str, &dec, &hex);
		printf("Ret: %d; %c, %s, %d, %x.\n", ret, cha, str, dec, hex);
		if (ret == 4)
			break;
	}

	// For lab4.2
	// Test 'Semaphore'
	int i = 4;

	sem_t sem;
	printf("Parent Process: Semaphore Initializing.\n");
	ret = sem_init(&sem, 2);
	if (ret == -1) {
		printf("Parent Process: Semaphore Initializing Failed.\n");
		exit();
	}

	ret = fork();
	if (ret == 0) {
		while (i != 0)
		{
			i--;
			printf("Child Process: Semaphore Waiting.\n");
			sem_wait(&sem);
			printf(".. Wait Over: ret = %d\n", ret);
			printf("Child Process: In Critical Area.\n");
		}
		printf("Child Process: Semaphore Destroying.\n");
		ret = sem_destroy(&sem);
		printf(".. Destroy ret = %d\n", ret);
		exit();
	} else if (ret != -1) {
		while (i != 0)
		{
			i--;
			printf("Parent Process: Sleeping.\n");
			sleep(128);
			printf("Parent Process: Semaphore Posting.\n");
			ret = sem_post(&sem);
			printf(".. Post ret = %d\n", ret);
		}
		printf("Parent Process: Semaphore Destroying.\n");
		sem_destroy(&sem);
		//exit();
	}

	// For lab4.3
	// Test 'Shared Variable'
	printf("==============TEST SHAREDVARIABLE=============\n");
	int number = 114514;

	sharedvar_t svar;
	ret = createSharedVariable(&svar, number);
	printf("Parent Process: create Shared Variable: %d  with value: %d\n", svar, number);
	if (ret == -1) exit();

	ret = fork();
	if (ret == 0) {
		number = readSharedVariable(&svar);
		printf("Child Process: readShared Variable: %d get value: %d\n", svar, number);
		sleep(128);

		number = readSharedVariable(&svar);
		printf("Child Process: readShared Variable: %d get value: %d\n", svar, number);
		number = 2333;
		writeSharedVariable(&svar, number);
		printf("Child Process: writeShared Variable: %d with value: %d\n", svar, number);

		exit();
	} else if (ret != -1) {
		number = -5678;
		sleep(64);

		writeSharedVariable(&svar, number);
		printf("Parent Process: writeShared Variable: %d with value: %d\n", svar, number);
		sleep(128);

		number = readSharedVariable(&svar);
		printf("Parent Process: readShared Variable: %d get value: %d\n", svar, number);
		sleep(128);

		destroySharedVariable(&svar);
		printf("Parent Process: destroyShared Variable: %d\n", svar);
		//exit();
	}

	// For lab4.4
	// TODO: You need to design and test the problem.
	// Note that you can create your own functions.
	// Requirements are demonstrated in the guide.

	// sem_init(&mutex, 1);           // 互斥信号量初始为1
    // sem_init(&sizeremain, BUFFER_SIZE);  // 空缓冲区初始为BUFFER_SIZE
	// printf("sizeremain=%d\n",sizeremain);
    // sem_init(&product, 0);            // 满缓冲区初始为0
    // printf("product=%d\n",product);

    // // 创建生产者进程
	// for(int i = 0; i < 4; i++) {
    //     int ret = fork();
    //     if(ret == 0) {
    //         producer(i + 1);  // 子进程执行生产者
	// 		printf("product=%d\n",product);
    //         exit();           // 防止子进程继续fork
    //     }
    //     sleep(128);  // 延迟创建下一个进程
    // }

    // // 创建消费者进程
    // int rett = fork();
    // if(rett == 0) {
		
    //     consumer();   // 子进程执行消费者
    //     exit();
    // }
    
    // // 父进程等待
    // while(1) {
    //     sleep(128);
    // }


	sem_init(&WriteMutex,1);
	sem_init(&CountMutex,1);
	sem_init(&QueueMutex,1);
	int rret=createSharedVariable(&Rcount,0);
	int rrret=createSharedVariable(&mod,0);
	printf("rret=%d rrret=%d\n",rret,rrret);
	
	for(int i=0;i<8;++i)
       { int ret = fork();
        if(ret == 0 && i%2==1) {
              // 子进程执行生产者
			writer();
            exit();      

			
        }
		else if(ret==0 && i%2==0)
		{
			reader();
			exit();
			
		}
        sleep(128);  // 延迟创建下一个进程
   }

    // // 创建消费者进程
    // int rett = fork();
    // if(rett == 0) {
		
    //     writer();   // 子进程执行消费者
    //     exit();
    // }
    
    // 父进程等待
    while(1) {
        sleep(128);
    }

	return 0;
}

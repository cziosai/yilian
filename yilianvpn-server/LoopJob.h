#ifndef LOOPJOB_H
#define LOOPJOB_H
#include <iostream>
#include <vector>
using namespace std;

std::vector<void *> jobs;
struct jobInfo
{
	int size;
	int destoryed;
	int sleeped;
}; 

class LoopJob
{
public:
	// 是否退出
	bool isQuit;
	// 等待下次执行时间 
	int waitSleep;
	// 每次执行循环次数 
	int loopCount;

	LoopJob()
	{
		UID++;
		id = UID;
		isQuit = false;
		waitSleep = 500;
		loopCount = 1;
		createJob(this);
	}

	~LoopJob()
	{
		for (int i = 0; i < jobs.size(); i++)
		{
			LoopJob *job = (LoopJob *)jobs[i];
			if(*job == *this)
			{
				jobs.erase(jobs.begin() + i);
				break;
			}
		}
		clearJob();
	}

	void quit()
	{
		isQuit = true;
	}

	// 虚构函数loop
	virtual bool loop()
	{
		return false;
	}
	
	// 虚构函数clearJob
	virtual bool clearJob()
	{
		return false;
	}

	bool operator==(const LoopJob &job)
	{
		return id == job.id;
	}

	long getId()
	{
		return id;
	}

	void createJob(LoopJob *job)
	{
		jobs.push_back(job);
	}

private:
	// 任务id
	long id;
	static long UID;
};

long LoopJob::UID = 0;

struct jobInfo loop_job()
{
	struct jobInfo info = {0};
	for(int i = 0; i < jobs.size(); i++)
	{
		LoopJob *job = (LoopJob*)jobs[i];
		if(job->isQuit)
		{
			jobs.erase(jobs.begin() + i);
			i--;
			info.destoryed++;
			continue;
		} 
		if(job->waitSleep > 0)
		{
			job->waitSleep--;
			info.sleeped++;
			continue;
		}
		int lcount = job->loopCount; 
		for(int j = 0; j < lcount; j++)
		{
			bool exit = job->loop();
			if(exit)
			{
				job->quit();
				jobs.erase(jobs.begin() + i);
				i--;
				info.destoryed++;
				break;
			}
			if(job->waitSleep > 0)
			{
				info.sleeped++;
				break;
			}
		}
	}
	info.size = jobs.size();
	return info;
}

#endif



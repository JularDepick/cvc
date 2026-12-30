#include <bits/stdc++.h>
#include <windows.h>
#include <conio.h>
//json.hpp 来源: https://github.com/nlohmann/json/blob/develop/single_include/nlohmann/json.hpp
#include "./include/json.hpp"
using namespace std;

//全局信息映射副本
int argc;
char** argv;
//命令执行状态码(状态码+状态描述) //应由函数维护
unsigned short echocode=0;
string echodesc="";
//执行结果 //应由函数维护
string restext="";

//自定义头文件(依赖头文件,所有可调用函数的头文件)
#include "./include/define.h"
#include "./include/const.h"
#include "./include/function.h"

int main(int _argc,char* _argv[]) {
	//映射信息到全局变量
	argc=_argc;
	argv=_argv;

	//判断参数数量
	if(argc<=1) {
		//无参数默认显示帮助文档
		cout<<getHelpText()<<endl;
		return 0;
	}

	//第一条参数(命令或选项的字符串)
	string cmdstr=argv[1];
	{	//查找并执行
		string (*fptr)()=nullptr;
		const int len=fvec.size();
		for(int i=0;i<len;i++) {
			if(fvec[i].fname==argv[1]) {
				//找到了
				fptr=fvec[i].fptr;
				//执行并获取结果
				restext=fptr();
				break;
			}
		}
		if(!fptr) {
			//没找到命令
			echocode=(isOpt(cmdstr)? _EROPT_:_ERCMD_);
		}
	}

	//处理状态码
	switch(echocode) {
		case _WELL_: {
			echodesc="";
			break;
		}
		case _EROPT_: {
			echodesc="未知的选项: " +cmdstr+" !\n";
			guessCommand();
			break;
		}
		case _ERCMD_: {
			echodesc="未知的命令: "+cmdstr+" !\n";
			guessCommand();
			break;
		}
		case _MISSARG_: {
			echodesc="缺失的参数: ";
			break;
		}
		case _OVERARG_: {
			echodesc="多余的参数: ";
			break;
		}
		case _FERARG_: {
			echodesc="非法的参数: ";
			break;
		}
		case _DENIED_: {
			echodesc="禁止的参数: ";
			break;
		}
		default: {
			echodesc="出现未知的错误,已记录到日志文件 cvc.log ,请反馈给开发者进行修复!";
			//写入未知错误日志
			logErr();
			break;
		}
	}

	//输出执行结果(带颜色)
	if(echocode!=_WELL_) {
		//错误信息用红色
		colorPrint(echodesc,0x0407);
		colorPrint(restext,0x0407,"\n");
	} else {
		//成功信息用绿色
		colorPrint(restext,0x0207,"\n");
	}

	return 0;
}

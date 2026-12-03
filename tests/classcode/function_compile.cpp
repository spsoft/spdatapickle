#include "dp_xyzaddrbookclass.hpp"

void useFunction()
{
	XYZGetContact function;
	SP_DPString * request = function.getRequest();
	XYZContact * response = function.getResponse();
	(void)request;
	(void)response;
}

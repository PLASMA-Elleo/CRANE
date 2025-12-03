#!/bin/bash
echo -e "You have set up the environment for \e[1mCREST\e[0m."
echo -e "Type \e[1mcflr\e[0m to run CFL-reachability module."

PTAHOME=`pwd`
Build='build'
export PATH=$PTAHOME/$Build/bin:$PATH
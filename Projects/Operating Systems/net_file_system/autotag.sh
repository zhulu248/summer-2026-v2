#!/bin/bash

# This script saves the source files used to compile and optionally pushes
# the version482 repo to the remote.

echo "$0 $@"

os=$(uname -s)
if [[ "$os" == "Darwin" ]]; then
    stat_arg="-f %m"
else
    stat_arg="-c %Y"
fi

# disallow manual typing of ssh passphrase
export SSH_ASKPASS=echo
export SSH_ASKPASS_REQUIRE=force

date=`TZ=America/Detroit date +%Y.%m.%d_%H.%M.%S`

# Get top level of working tree
top=`git rev-parse --show-toplevel`
if [[ $? -ne 0 ]]; then
    echo "Error: Not in a git repository.  Please run autotag.sh from a git repository."
    exit 1
fi

cd "$top"

# Get name of main repo and make sure it's not a version482 repo
repo=`git remote -v | grep 'eecs482.*(push)' | tail -n 1`
if [[ ${repo} =~ version482 ]]; then
    echo "Error: In a version482 repository.  Please run autotag.sh from the main project repository."
    exit 1
fi

if [[ ${repo} =~ (eecs482/[a-z.]+[0-9]+) ]]; then
    repo=${BASH_REMATCH[1]}
else
    echo "Error: Can't get name of main project repository.  Please run autotag.sh from the main project repository."
    exit 1
fi

# Clone version482 repo if needed
if [[ ! -e ".version482" ]]; then
    out=`git clone "git@github.com:${repo}.version482" .version482 2>&1`
    if [[ $? -ne 0 ]]; then
	echo "$out"
        echo "Error: Can't clone version482 repository."
        exit 1
    fi
fi

# Make sure version482 is in its own repo
if [[ -d ".version482" ]]; then
    version482_top=`(cd .version482; git rev-parse --show-toplevel)`
    if [[ $? -ne 0 ]]; then
        echo "Error: .version482 is not a git repository"
        exit 1
    fi
    if [[ ${version482_top} == ${top} ]]; then
        echo "Error: .version482 is part of the main project repository."
        exit 1
    fi
else
    echo "Error: .version482 is not a git repository"
    exit 1
fi

# Make sure origin for version482 is consistent with origin for main repo
# (in case repos were renamed).
(cd .version482; git remote set-url origin git@github.com:${repo}.version482)

# Compute correct branch for this local repo
username=${USER//[^a-zA-Z0-9]/}
branch=${username}${os}
if [[ -f "/etc/os-release" ]]; then
    branch=${branch}`cat /etc/os-release | grep "^ID=" | sed "s/^.*=//"`
fi
branch=${branch}${top}
branch=${branch//[^a-zA-Z0-9]/}

# Make sure the version482 repo is on the correct branch
branch1=`cd .version482; git branch --show-current`

if [[ ${branch1} != ${branch} ]]; then
    # Try to checkout branch, in case this branch already exists
    (cd .version482; git checkout ${branch} > /dev/null 2>&1)
    if [[ $? -ne 0 ]]; then
        # Branch didn't exist (this is the common case).  Try to create the branch
	# (set up tracking below).
	(cd .version482; git checkout -b ${branch} --no-track > /dev/null 2>&1)
        if [[ $? -ne 0 ]]; then
	    echo "$out"
            echo "Error: can't create branch for this version482 repository."
            exit 1
        fi
    fi
fi

# Make sure the version482 repo's upstream is set to the corresponding
# branch on github
remote=`cd .version482; git rev-parse --abbrev-ref '@{upstream}' 2> /dev/null`
if [[ $? -ne 0 || ${remote} != "origin/${branch}" ]]; then
    # Try to pull from github, in case branch already exists on github
    (cd .version482; git pull origin ${branch} > /dev/null 2>&1)

    # Set upstream to github, and create branch on github if needed
    out=`(cd .version482; git push --set-upstream origin ${branch} 2>&1)`
    if [[ $? -ne 0 ]]; then
	echo "$out"
	echo "Error: can't add upstream reference to remote version482 repository."
	exit 1
    fi
fi

# Process command-line arguments
push=0
modified_file=""
for arg in "$@"; do
    if [[ "$arg" = "push" ]]; then
        push=1
    elif [[ ! -f "$arg" ]]; then
        echo "Error: $arg does not exist"
        exit 1
    else
        # Make sure file is in the main repo
        git ls-files --error-unmatch "$arg" > /dev/null 2>&1
        if [[ $? -ne 0 ]]; then
            echo "Error: $arg has not been added to the git repository"
            exit 1
        fi

        # Update the version482 repo
        basename=`basename ${arg}`
        cp "${arg}" ".version482/${basename}"
        (cd .version482; git add -f "${basename}")

        # Find last modification time among files that have been locally modified
        git status --porcelain "$arg" | grep -E '^( M|AM|M)' > /dev/null 2>&1
        if [[ $? -eq 0 ]]; then
            m=`stat ${stat_arg} "$arg"`
            if [[ ${modified_file} == "" || ${m} -gt ${modified_time} ]]; then
                modified_time=${m}
                modified_file=${arg}
            fi
        fi
    fi
done

# Commit the version482 repo
(cd .version482; git commit --allow-empty -m "autotag" > /dev/null)

# Push version482 repo (if requested on the command line).
if [[ $push -eq 1 ]]; then
    (cd .version482; git push --quiet &)
fi

# Make sure versions are being kept
min="20251019"
if [[ ${modified_file} != "" ]]; then
    version=`cd .version482; git log --grep="^vscode" --grep="^vim" --grep="^clion" -1 --format="%B" | sed 's/ .*//' | sed 's/^.*-//'`
    if [[ ${version} != "" && ${version} < ${min} ]]; then
        echo "*** Please update your version482 extension to ${min} or higher. ***"
    fi

    version_time=`cd .version482; git log --grep="^vscode" --grep="^vim" --grep="^clion" -1 --format="%ct"`
    if [[ $? -ne 0 || ${version_time} == "" || $((${modified_time} - ${version_time})) -gt 3600 ]]; then
        echo "Error: ${modified_file} is newer than local version482 history.  Please edit your code with Visual Studio Code or Neovim, with the version482 extension enabled."
        exit 1
    fi
fi

exit 0

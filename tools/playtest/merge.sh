# merge.sh DIR REPO TITLE BODY: PR and merge, only while origin/main holds nothing this branch hasn't
cd $1; git fetch -q; [ -z "$(git log --oneline HEAD..origin/main)" ] || { echo "MAIN MOVED: $(git log --oneline HEAD..origin/main | head -3)"; exit 1; }
b=$(git branch --show-current); git push -q -u origin $b 2>&1 | tail -1
n=$(gh api repos/CaptainLegbreak/$2/pulls -f title="$3" -f head=$b -f base=main -F body=@$4 --jq .number); echo $n; sleep 5
git fetch -q; [ -z "$(git log --oneline HEAD..origin/main)" ] || { echo "MAIN MOVED, PR left open"; exit 1; }
gh api -X PUT repos/CaptainLegbreak/$2/pulls/$n/merge -f merge_method=merge -f sha=$(git rev-parse HEAD) --jq .message

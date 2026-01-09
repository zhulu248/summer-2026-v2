// Query 5
// Find the oldest friend for each user who has a friend. For simplicity,
// use only year of birth to determine age, if there is a tie, use the
// one with smallest user_id. You may find query 2 and query 3 helpful.
// You can create selections if you want. Do not modify users collection.
// Return a javascript object : key is the user_id and the value is the oldest_friend id.
// You should return something like this (order does not matter):
// {user1:userx1, user2:userx2, user3:userx3,...}

function oldest_friend(dbname) {
    db = db.getSiblingDB(dbname);

    let results = {};

    // TODO: implement oldest friends

    // 1) Unwind
    const flat_users = db.users.aggregate([
        { $unwind: "$friends" },
        { $project: { _id: 0, user_id: 1, friend: "$friends" } }
    ]).toArray();

    // 1b) Reverse the friend id pairs
    const flat_users_rev = flat_users.map(e => ({
        user_id: e.friend,
        friend: e.user_id
    }));

    // 2) Union so that friends go both ways
    const all_flat = flat_users.concat(flat_users_rev);

    const friend_groups = {};
    all_flat.forEach(e => {
        if (!friend_groups[e.user_id]) {
            friend_groups[e.user_id] = new Set();
        }
        friend_groups[e.user_id].add(e.friend);
    });

    // 3) Iterate through each friend group and find oldest friend
    for (let uid in friend_groups) {
        const friendsArr = Array.from(friend_groups[uid]);
        const oldest = db.users.find(
            { user_id: { $in: friendsArr }, YOB: { $type: "number" } },
            { _id: 0, user_id: 1, YOB: 1 }
        ).sort({ YOB: 1, user_id: 1 }).limit(1).next();
        if (oldest)
            results[uid] = oldest.user_id;
    }

    return results;
}

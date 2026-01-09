// Query 6
// Find the average friend count per user.
// Return a decimal value as the average user friend count of all users in the users collection.

function find_average_friendcount(dbname) {
    db = db.getSiblingDB(dbname);
    let totalUsers = db.users.count();
    let totalFriendCount = db.users.aggregate([
        { $group: { 
            _id: null, 
            totalFriends: { $sum: { $size: "$friends" } } 
        }}
    ]).toArray()[0].totalFriends;
    return totalFriendCount / totalUsers;
}
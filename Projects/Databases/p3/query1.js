// Query 1
// Find users who live in city "city".
// Return an array of user_ids. The order does not matter.

function find_user(city, dbname) {
    db = db.getSiblingDB(dbname);

    let results = [];
    // TODO: find all users who live in city
    // db.users.find(...);
    // See test.js for a partial correctness check.
    const cur = db.users.find({ "hometown.city" : city }, { user_id: 1, _id: 0 });
	cur.forEach(u => results.push(u.user_id));

    return results;
}

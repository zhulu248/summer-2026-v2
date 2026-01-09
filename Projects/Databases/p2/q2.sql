/*

Query 2: Lonely Users (12 points)

Public: 6 points • Private: 6 points

Query 2 asks you to identify all of the Fakebook users with no Fakebook friends. 
For each user without any friends, report their ID, first name, and last name. 
The users should be reported in ascending order by ID. 
If every Fakebook user has at least one Fakebook friend, 
you should return an empty FakebookArrayList.

*/

SELECT u1.user_id, u1.first_name, u1.last_name
FROM Public_Users u1
WHERE NOT EXISTS (
    SELECT 1
    FROM Public_Friends F 
    WHERE u1.user_id = F.user1_id OR u1.user_id = F.user2_id
)
ORDER BY u1.user_id ASC;

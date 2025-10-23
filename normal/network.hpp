#pragma once

#include "types.hpp"
#include "config.hpp"
#include <vector>
#include <unordered_map>
#include <string>
#include <queue>
#include <optional>
#include <set>
#include <random>
#include <algorithm>
class Network {
public:
    Network();
    
    // Load network from JSON snapshot
    void load_snapshot(const std::string& path);
    
    // Find shortest path with capacity constraint
    std::optional<Path> find_path(NodeId src, NodeId dst, PaymentAmount amount);
    
    // Apply payment along path (returns true if successful)
    bool apply_payment(const Path& path, PaymentAmount amount);
    
    // Get all node IDs
    const std::vector<NodeId>& get_all_nodes() const { return all_nodes_; }
    
    // Get number of nodes
    size_t num_nodes() const { return all_nodes_.size(); }

    const std::vector<Edge>& get_edges(NodeId node_id) const {
        if (node_id >= adj_list_.size()) {
            static const std::vector<Edge> empty;
            return empty;
        }
        return adj_list_[node_id];
    }
    
    std::vector<Edge>& get_mutable_edges(NodeId node_id) {
        if (node_id >= adj_list_.size()) {
            static std::vector<Edge> empty;
            return empty;
        }
        return adj_list_[node_id];
    }

    const std::unordered_map<std::string, NodeId>& get_node_ids() const { return pubkey_to_id_; }
    void prune_network(double keep_fraction);
    std::vector<std::vector<Edge>> adj_list_;
    void reopen_channel(NodeId from, NodeId to);
    void saturate_all_channels_random();

private:
    // Adjacency list representation
    Edge* find_edge(NodeId from, NodeId to);
    
    // Mapping between string pubkeys and NodeIds
    std::unordered_map<std::string, NodeId> pubkey_to_id_;
    std::unordered_map<NodeId, std::string> id_to_pubkey_;

    struct PairHash {
        size_t operator()(const std::pair<NodeId, NodeId>& p) const {
            return std::hash<NodeId>()(p.first) ^ (std::hash<NodeId>()(p.second) << 1);
        }
    };


    std::unordered_map<std::pair<NodeId, NodeId>, CapacityMsat, PairHash> original_capacities_;

    
    // All node IDs (for payment generator)
    std::vector<NodeId> all_nodes_;
    
    // Next available node ID
    NodeId next_node_id_;
    
    // Helper functions
    NodeId get_or_create_node_id(const std::string& pubkey);
    void add_edge(NodeId from, NodeId to, CapacityMsat capacity);
    
    // Fast BFS for pathfinding
    std::optional<Path> bfs_path(NodeId src, NodeId dst, PaymentAmount amount);
    std::set<NodeId> select_nodes_to_keep(size_t target_nodes);
    void ensure_connectivity(std::set<NodeId>& nodes_to_keep, size_t target_nodes);
    std::vector<std::set<NodeId>> find_connected_components(const std::unordered_map<NodeId, std::vector<NodeId>>& subgraph, const std::set<NodeId>& nodes);
    std::optional<std::vector<NodeId>> find_bridge_path(NodeId src, NodeId dst);
    void trim_to_exact_size(std::set<NodeId>& nodes_to_keep, size_t target_size);
    bool is_subgraph_connected(const std::set<NodeId>& nodes);
    void remove_nodes_not_in_set(const std::set<NodeId>& nodes_to_keep);


std::set<std::string> blacklist = {"039761972de6265107a60185e873c38ceca1944a6e4646528ef3ca97748c2f7043",
 "03757c9209c490f48a3d591a5e71274cfafa26c8cc94903188d5743ea846f121da",
 "038ecb7ca4dfc44d5bad17e2a5fe88df9272fc93c89797566b3d4dd5092f52d91e",
 "03b5d6336355887f198638e2eecd516a602edd852e0eb370d371757d41246d4b2f",
 "02336be27798a20751bf71a94f3e3706673505affdd78c50f68881dac608b77586",
 "02a7792c657562b66bc87e5a2b98d32e8cd9fc16fab40cb67124472bf6b470beb8",
 "032dfc1202f62691eba243d99a794b4fba37d46c53ba9c4a9b605cb7dbd4bf989d",
 "02a3598bdc040dfd65d5da21175c142a3762616898e9db1ad0b69ba97b52d3e845",
 "03dbb72736cc67dcd744d9fa391fb1222ef317fe5ed40bfcf5466b076f0c132115",
 "03b1bc8c9e847913a9c7b1c8473e34784d08d61b3b98a69aed5f0eeb4461b73ba2",
 "02b9038104848817525a18d26aaf2242cf39690a894dd65771b742248480aabbd1",
 "02f7dcc28e15c0b55238a0f7db02b2082b1c2fa5adf66ff96e79db8f7ae17fe7d3",
 "0376d5f080a131ac87861436b8ac8642013fe26d0e22313343c5c0129178280ce9",
 "03cee6f7bab124aa0010ca14e1d4e2d3970745edf2955b4d78364020e3f92e47fc",
 "03ecb05f85a92c59997263774c88a3b8c459cabc734f853f74708dfb702e704ff7",
 "0336b2a0615d80f657623c55be12bfd126ac9e8ac35fc9c85efb9a903cc0ba7f55",
 "02fcc561027bcbf245026774c848d62bbd1c71116116200592145c79f69a5a3dab",
 "039b3d2518075fbc6f5248f3957f9ab774285b6eecdaae57a3742bc0f7ebff09a6",
 "02ed6d58db3369dc2f274aa7c8f71c647e9f52b01b404b55bc019ac4f0bab5f0ed",
 "03f012ebf5d34d4e6118afa3d130a677882e2b60cc136402df043eb6452035a0bc",
 "039132ee723394d7d61e16bcb8f5cf16d3406da5eb945011765e14a9d77890d932",
 "02972cfd664cfb3808d28500671ac15b989349b6c8ac8cada4927bb27ba3d9113c",
 "02fdd51d745a9b4ff0b73eacee386a826674af13aa737fa2e0768d7f5e7226189a",
 "0378e8cc7c1c6e8f11d6d3e754e41adf2b6cf5993ddbed60c7682056065c659de6",
 "023412a2105da50df5bf6f43f7c83dac46a3b50eeb02c5461d97cff64970ad256f",
 "02de11c748f5b25cfd2ce801176d3926bfde4de23b1ff43e692a5b76cf06805e4a",
 "03442fc6ede3c93e5daa3f38cdf7478839ad77469f68d4cee331c62e0218aabfff",
 "02e13839b00f838d830181519eb4eac1ea49050bce13943fb343742e0aa70ff06a",
 "034d6e2dfbfd495149635bf16064fb6fef4789e30cafa558fba112f7e22305c299",
 "02704f6cfc96c6f9798761b65627421650f544859756ef92032776568678ccc69c",
 "02efa628103b4780b35ebf057d4d7c9098e65c8dd4a5c8fbf292ee32c3fa41aaee",
 "02837e0e96b86a4c0155e5dd691d5bbb4833e3e15bd98b0a8a1a835853f18a40ec",
 "032b9f5575f4b3f273574f9a2b932a963267d693aeea2bcdc9b24386938edd4c9c",
 "02a524e938caddeced37d1836d65d9b1271d758641b6b1596bd5ab5fadfccd3d05",
 "0222d694f2bc588ea57ee74b6d6c3a0da43d260d7ea89d0f1825ac1ba780e8afd6",
 "037a270d3881cba1086f6be2d768df3ff724fbf49e3a154d9402f1ddca8a66e6cc",
 "02323192cc7ed72c86128600767a9bf1cfafc8e610e89df528e20532153ff186b2",
 "02e351dd3323dc3dc16449614606161dbb9c7a877351b3ee536847a10c11314cb8",
 "037283279340b6b36aee2e2699abca0797a5c56aa630899da5487d76b287875531",
 "02ece5f09deb9b0cb294538a18da7f995ecbd30f84a30ef2950aac093ed3c5e53d",
 "021b71aa52d2531f2567afd2d3503ba4b5750ab982f36b10c8e2606f266a3dc3f4",
 "0283065d6d5b1fbeaa1f21e62755b4b834c4fabd2765d9522f5a79ec216fec3013",
 "033a9805397628c1492a1280c129588d43ccba012ba0ff32a50cace3b670c1e608",
 "03845ed956af9ee8fd10e5dc4ec881a1198bd3859f0ff841b08522ef0e7cea63fd",
 "0213240161ea467088465f8faf4027d3303e1edd33e1e104d1131a3dddb6deb0f3",
 "02aa2b6121372e0f2545cdff04dc2f5829c01eb83dc8d85f1c72dfc45be83c7cad",
 "02f2eaac41f185fd3f3d9e8b1192e74de4af95b999959dfbf45f1f1e5c9d709fc7",
 "021ab60a35eb67e9189fbce130f1d795b7bd367dc6273e637a1fe13c4dc501997b",
 "026170054f8608b2a93817266c0ed1da322c2e23924aaf49bd7fbdc39eb8e7dcec",
 "03e9c020108d4c4dd38aec6d1fcc0c7eda0294390cbd196ff330c48b68b7116983",
 "0399cd9a37f87b2ac5b8f336e46490d32ba85bc763c09e3ab07429596292a3a1e8",
 "028a7159e006d51863c56da3977ca17e314ea881484c8eafc78844fa6752960ccb",
 "03bbd4af075415957884548b977db06bcf9da45a967d8cff8cc40fa2d34f0c13cd",
 "0281353a136945c307e17c946550427f04dade52a961b651dcbf8d78e48aae0045",
 "02398a1734a99664747945faa205c1e679d2f9d95963050443a14e0c4aec2916a7",
 "031197e6a198d31ab8204da9331e79d85d134119334394a5d85aa10296a74e3a74",
 "0348080200c39014b092f469f3fd3ce54fc3b28ba59c6bb1ed60ff3a2c1acc05d0",
 "02639456a040efd69f9b8da5d38e6de31d5beab14b740d0996ca0e512378295801",
 "034e59dd95213f4469e0b5fe5f066563b14942ad979a85521b1e6967543105cea8",
 "020f8363ad94347f39f8074421e14ede27c4046fa28680553ed10982c77f30f83b",
 "021c3d16c849941d7de2f2b520c263657452309a12fb2bf08e9e98c98e82689da2",
 "03f80e3a187128667b2300a90ee7034f412749d02c649b3b2278005d71691a0f72",
 "039f8df733a67e9c9c30788de7b3936074b53309e43b58839edcd51683c258b775",
 "03fd8fc0ebff9663afbf553dea0e3fd0e899b2b5bbbd8ff22e95babf9ba41c296a",
 "031c0d8356994448e6859d7d767c792f8af4b86fe19d62e3431aba0488c0522931",
 "033ffd4c983de6f35cfa54f43fc31c2774adc191afc944f5112d017700e33b69ce",
 "020605d79106b5a27a94436c57f56c4d04015c902aac9739f71d5ed9b18e24d3d1",
 "02de8e67805ce583ab98134a112eeadd1f72e88ac30d394e4323c9d5bd78796eae",
 "03646fa3a3ef9024f0a4f014e472c49f284b6fdc83534e6603d74ce660ce5aebf2",
 "029b35e8d1679db5c5cf19b8e873c00347e47ba7c4eada82cfee479ce5f577bd30",
 "02fd092fccb7f10e9f67b216eb5523c882646016fe1d887a00bf4ea489c365d230",
 "0269183e41125357cfda30cc35bd0e24bb6232330dbabfac8736dbb01a416d2a6c",
 "0311c560d75398317ae2931c64b800f7151f5a55a558b25012346268052782e0d4",
 "0367da8af6aaee4ebd632f78fe49baf8e3666be363f20aa940d4681d9a997a85a1",
 "0384563f259529511f5d22e5f160c650affb5dfcdc4fc0911e3621147a65283d4e",
 "0232ae4cc5aa3d53b996bcdc8b5e66ed02bf3283ad2369b62fbdeb44483d4dec6d",
 "0249e6f5303d08f0681c0e7f95cbbdeac1e20c9b45c4f2765f2ddbfbdad25d9997",
 "03e350854fa4f28f266830801c77a8c0f396699a542f5128596a86205ac82819aa",
 "03dbe3fedd4f6e7f7020c69e6d01453d5a69f9faa1382901cf3028f1e997ef2814",
 "030753bc6bfcd5f2a76c45fde5e11795b74942bda05fee6e4f0e49d5c2232e20b3",
 "023412b3224aa7d755511544df4e644a23a535b2b9f2b9ff2eb240c6398dba12b3",
 "026557fa71fbc8c8c8605079c12e8813dbda847770ca0dfba2ba7f3bdccc5375f8",
 "0227c95e806ebe033cc174a0e35cbf8855d8368d759485e8d07737cb858f6e18d8",
 "03c67a39853bb405b9fac7622fa68b094edff8346d7d3cd34491d5840e2ed8b829",
 "02ccb1ae2d5e40401e46a45f7d454bc89b53748723510869a5e1212e35e6d0c953",
 "02ff8803de27cf42e86b85520a69e59eae89c04ffba67fe1bc86526e6dce0f4445",
 "03beb830f9d3aed8ba1f4acf7c4e1aa46cf6cbd29ca2cea8ba429f8c1cb68bd841",
 "03fc8aaec61b42da62e36f5473623ca9b91285d7af62c6189d14bcf84c549d473b",
 "033c5fa3196d5c62bdfb63e28f041841e094274566d4051b8113eb3550a01473e4",
 "0349891db59a34b3c943084d2459dbfda359f87ed8c525828315f3420c4c32c96a",
 "03dc4a42f30c2c6c3e8f862e078e88b5ad12e68e394024e1b4488b34664093afd6",
 "03e5c00309b869458f79a2f264423752ae14fc1b2f180ef53a0eca9e03c347e6cc",
 "0315094d78b565336b267c07bafdda2c82e53fd0f1d0a7fa520cd27ef7c5afcccc",
 "03214d3213d6da40265099466f500d8f4812ce2c23af027b994484dbe932444b9e",
 "035640a15c3e73007466cd2d1dbd499361cf57dcbc17c41ccdd82777b036616141",
 "027b60a98030f3d1745dd65281632640f83ef36bfdfbeab91816685170704d041d",
 "0386a835a2e61bc5a63632a52cab9ec56e75beecdc28222b9133ae4bd2a37c6c42",
 "03c981ed4ad15837f29a212dc8cf4b31f274105b7c95274a41449bf496ebd2fe10",
 "02d8cd00cb6399f6694d2b9cd0a7e5754b0e531fbd570e8275f4f2f26cbafc84f6",
 "02928936dbbc96f7f7184bda0de2c80322b412828ae357ce65032936c5fccdbb05",
 "0293f4e46212a07e1ac4a8ebd9ef9e90e2c77300d3756de0f54540a7a515bae56e",
 "03113d4fc8687c804ac8c15c9966dc813edc13a4e8d7f0832056ab0b081a88b98b",
 "02068bdced33742b89b373bc95ddbfda9db45abb204b7f3728771754f50ec108f0",
 "0259b581765d341eae3556f209d604b6cb20505138320558a3201587aed63ead3f",
 "034aff6ce872ea4fff040fa776f9d3a7d68e31e15c075a060180e7decc84d8068e",
 "035113f62138cdcfd391e1f97550aecb08938f58e86b47d739085dd898b0509fc0",
 "022d296a1aef812641dcae037dfb9cb76149143e929f0955370a87e547a105e864",
 "037a13a4305bd2b0ea533ce25a9a84416011d441d6c2b17ccec7ff7e16f3a2739e",
 "02e323664d56d8b254710e1b23708537c4880778af28af9f067d01595d9bca66ab",
 "0237e5bca31371c77c6ea77a4852083d77799aa100dfdb02245914e17619e84180",
 "03124617c4dd53d1931ea1613591bf4355e52fda78874589d0a49aff4f253476f0",
 "036b086acef570d8172aa2e038e6e1cfbde560024eda1f8bc7d774d4705cf0b30b",
 "02e5ee91fb400aa19249a123f304453465a87ef101f27a921fddf60e2a4508c2fb"};


};
